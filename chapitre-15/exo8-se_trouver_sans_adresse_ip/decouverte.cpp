// Decouverte des hotes sur le reseau local, sans saisir d'adresse IP.
//
// Usage :  decouverte <nom> [portJeu]
//   nom      nom de cette machine tel qu'il apparait chez les autres
//   portJeu  port de jeu annonce dans la balise (7777 par defaut)
//
// Au clavier : "m <adresse> <port>" ajoute un hote a la main (secours),
//              "q" quitte.

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET Socket;
static void FermerSocket(Socket s) { closesocket(s); }
static const Socket SOCKET_INVALIDE = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int Socket;
static void FermerSocket(Socket s) { close(s); }
static const Socket SOCKET_INVALIDE = -1;
#endif

// Deux ports differents : la balise ne doit jamais gener le jeu.
static const int PORT_BALISE = 7778;
static const int PORT_JEU_DEFAUT = 7777;

static const long long PERIODE_BALISE_MS = 1000; // une balise par seconde
static const long long PEREMPTION_MS = 3000;     // trois balises manquees : parti
static const long long PAUSE_BOUCLE_MS = 10;

struct Hote
{
    std::string nom;
    std::string adresse;
    int portJeu = 0;
    long long derniere = 0; // instant de la derniere balise
};

static long long Maintenant()
{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

static bool RendreNonBloquant(Socket s)
{
#ifdef _WIN32
    u_long un = 1;
    return ioctlsocket(s, FIONBIO, &un) == 0;
#else
    int drapeaux = fcntl(s, F_GETFL, 0);
    return drapeaux >= 0 && fcntl(s, F_SETFL, drapeaux | O_NONBLOCK) == 0;
#endif
}

static Socket OuvrirSocket()
{
    Socket s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == SOCKET_INVALIDE)
    {
        return s;
    }
    int oui = 1;
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&oui), sizeof(oui));
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&oui), sizeof(oui));
#ifdef SO_REUSEPORT
    setsockopt(s, SOL_SOCKET, SO_REUSEPORT, reinterpret_cast<const char*>(&oui), sizeof(oui));
#endif
    return s;
}

static void Envoyer(Socket s, const std::string& message, const char* adresse, int port)
{
    sockaddr_in dest;
    std::memset(&dest, 0, sizeof(dest));
    dest.sin_family = AF_INET;
    dest.sin_port = htons(static_cast<unsigned short>(port));
    if (inet_pton(AF_INET, adresse, &dest.sin_addr) != 1)
    {
        return;
    }
    sendto(s, message.c_str(), static_cast<int>(message.size()), 0,
           reinterpret_cast<const sockaddr*>(&dest), sizeof(dest));
}

int main(int argc, char** argv)
{
    std::string monNom = argc > 1 ? argv[1] : "machine";
    int monPortJeu = argc > 2 ? std::atoi(argv[2]) : PORT_JEU_DEFAUT;

#ifdef _WIN32
    WSADATA donnees;
    if (WSAStartup(MAKEWORD(2, 2), &donnees) != 0)
    {
        std::cerr << "WSAStartup a echoue\n";
        return 1;
    }
#endif

    // Socket de reception : lie au port de balise, NON BLOQUANT.
    Socket ecoute = OuvrirSocket();
    if (ecoute == SOCKET_INVALIDE)
    {
        std::cerr << "socket impossible\n";
        return 1;
    }
    sockaddr_in local;
    std::memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(PORT_BALISE);
    if (bind(ecoute, reinterpret_cast<const sockaddr*>(&local), sizeof(local)) != 0)
    {
        std::cerr << "bind impossible sur le port " << PORT_BALISE << "\n";
        return 1;
    }
    if (!RendreNonBloquant(ecoute))
    {
        std::cerr << "impossible de rendre le socket non bloquant\n";
        return 1;
    }

    // Socket d'emission : separe, jamais lie au port de balise.
    Socket emission = OuvrirSocket();

    // Saisie manuelle : un fil lit le clavier sans jamais bloquer la boucle.
    std::mutex verrou;
    std::vector<std::string> saisies;
    std::atomic<bool> quitter(false);
    std::thread clavier([&]() {
        std::string ligne;
        while (std::getline(std::cin, ligne))
        {
            std::lock_guard<std::mutex> garde(verrou);
            saisies.push_back(ligne);
            if (ligne == "q")
            {
                break;
            }
        }
        quitter = true;
    });
    clavier.detach();

    std::map<std::string, Hote> hotes;          // cle : adresse:port, donc sans doublon
    std::vector<std::pair<std::string, int>> manuels; // hotes saisis a la main
    long long derniereBalise = 0;
    long long dernierAffichage = 0;

    std::cout << "ce programme : " << monNom << ", port de jeu " << monPortJeu
              << ", port de balise " << PORT_BALISE << "\n";
    std::cout << "secours : tapez  m <adresse> <port>  puis Entree ; q pour quitter\n";

    while (!quitter)
    {
        long long maintenant = Maintenant();

        // 1. Une balise par seconde, en diffusion et vers les hotes saisis a la main.
        if (derniereBalise == 0 || maintenant - derniereBalise >= PERIODE_BALISE_MS)
        {
            std::string balise = "BAL " + monNom + " " + std::to_string(monPortJeu);
            Envoyer(emission, balise, "255.255.255.255", PORT_BALISE);
            for (const auto& m : manuels)
            {
                Envoyer(emission, balise, m.first.c_str(), PORT_BALISE);
            }
            derniereBalise = maintenant;
        }

        // 2. Reception : on vide ce qui est arrive, puis on rend la main.
        for (;;)
        {
            char tampon[256];
            sockaddr_in expediteur;
            socklen_t taille = sizeof(expediteur);
            int recu = static_cast<int>(recvfrom(ecoute, tampon, sizeof(tampon) - 1, 0,
                                                 reinterpret_cast<sockaddr*>(&expediteur), &taille));
            if (recu <= 0)
            {
                break; // rien a lire : on ne bloque pas
            }
            tampon[recu] = '\0';

            std::istringstream flux(tampon);
            std::string type, nom;
            int portJeu = 0;
            flux >> type >> nom >> portJeu;
            if ((type != "BAL" && type != "REP") || nom.empty() || nom == monNom)
            {
                continue; // pas une balise, ou la mienne : je ne m'affiche pas
            }

            char texte[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &expediteur.sin_addr, texte, sizeof(texte));
            std::string adresse = texte;
            std::string cle = adresse + ":" + std::to_string(portJeu);

            bool inconnu = hotes.find(cle) == hotes.end();
            Hote& hote = hotes[cle];
            hote.nom = nom;
            hote.adresse = adresse;
            hote.portJeu = portJeu;
            hote.derniere = maintenant; // on garde l'instant de la derniere balise

            // Un hote qu'on ne connaissait pas recoit notre balise en retour direct :
            // utile quand la diffusion ne passe que dans un sens.
            if (inconnu && type == "BAL")
            {
                Envoyer(emission, "REP " + monNom + " " + std::to_string(monPortJeu),
                        adresse.c_str(), PORT_BALISE);
            }
        }

        // 3. Saisies manuelles.
        {
            std::lock_guard<std::mutex> garde(verrou);
            for (const std::string& ligne : saisies)
            {
                std::istringstream flux(ligne);
                std::string commande, adresse;
                int port = 0;
                flux >> commande >> adresse >> port;
                if (commande == "m" && !adresse.empty() && port > 0)
                {
                    sockaddr_in test;
                    if (inet_pton(AF_INET, adresse.c_str(), &test.sin_addr) == 1)
                    {
                        manuels.push_back({adresse, port});
                        Hote& hote = hotes[adresse + ":" + std::to_string(port)];
                        hote.nom = "manuel";
                        hote.adresse = adresse;
                        hote.portJeu = port;
                        hote.derniere = maintenant;
                        Envoyer(emission, "BAL " + monNom + " " + std::to_string(monPortJeu),
                                adresse.c_str(), PORT_BALISE);
                        std::cout << "ajoute a la main : " << adresse << ":" << port << "\n";
                    }
                    else
                    {
                        std::cout << "adresse invalide : " << adresse << "\n";
                    }
                }
            }
            saisies.clear();
        }

        // 4. Retrait des hotes qui se taisent : age > peremption, on les enleve.
        for (auto it = hotes.begin(); it != hotes.end();)
        {
            if (maintenant - it->second.derniere > PEREMPTION_MS)
            {
                it = hotes.erase(it);
            }
            else
            {
                ++it;
            }
        }

        // 5. Affichage de la liste, une fois par seconde.
        if (maintenant - dernierAffichage >= 1000)
        {
            std::cout << "---\n";
            for (const auto& paire : hotes)
            {
                const Hote& h = paire.second;
                std::string etiquette = h.nom == "manuel" ? h.adresse : h.nom;
                std::cout << "hote : " << etiquette << ", port : " << h.portJeu
                          << ", age : " << (maintenant - h.derniere) << "\n";
            }
            std::cout.flush();
            dernierAffichage = maintenant;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(PAUSE_BOUCLE_MS));
    }

    FermerSocket(ecoute);
    FermerSocket(emission);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
