#include <iostream>
#include <map>
#include <string>

struct Objet
{
    std::string proprietaire; // vide tant que l'objet est libre
};

int main()
{
    std::string hote;
    int n = 0;
    std::cin >> hote >> n;

    std::map<std::string, Objet> objets;
    int refus = 0;

    for (int i = 1; i <= n; ++i)
    {
        std::string acteur;
        std::string action;
        std::string nom;
        std::cin >> acteur >> action >> nom;

        Objet& objet = objets[nom]; // l'objet est rencontre : libre au depart
        std::cout << i << " " << acteur << " " << action << " " << nom << " ";

        if (action == "SAISIR")
        {
            if (objet.proprietaire.empty())
            {
                objet.proprietaire = acteur;
                std::cout << "ACCORDE\n";
            }
            else if (objet.proprietaire == acteur)
            {
                std::cout << "DEJA A VOUS\n";
                ++refus;
            }
            else
            {
                std::cout << "TENU PAR " << objet.proprietaire << "\n";
                ++refus;
            }
        }
        else
        {
            if (objet.proprietaire == acteur)
            {
                objet.proprietaire.clear();
                std::cout << "RENDU\n";
            }
            else
            {
                std::cout << "PAS A VOUS\n";
                ++refus;
            }
        }
    }

    // Libre, ou tenu par l'hote lui-meme : le proprietaire final est l'hote.
    int libres = 0;
    for (const auto& paire : objets)
    {
        if (paire.second.proprietaire.empty() || paire.second.proprietaire == hote)
        {
            ++libres;
        }
    }

    std::cout << "REFUS " << refus << "\n";
    std::cout << "LIBRES " << libres << "\n";
    return 0;
}
