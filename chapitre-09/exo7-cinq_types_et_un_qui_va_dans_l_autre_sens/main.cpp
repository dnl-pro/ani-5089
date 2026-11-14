#include <iostream>
#include <map>
#include <string>

int main() {
    long long a = 0;
    if (!(std::cin >> a)) {
        return 0;
    }

    // Pour chaque action declaree : vrai si c'est une sortie (HAPTIC).
    std::map<std::string, bool> sortie;
    long long entrees = 0;
    long long sorties = 0;

    for (long long i = 0; i < a; ++i) {
        std::string nom;
        std::string type;
        if (!(std::cin >> nom >> type)) {
            break;
        }
        if (type == "HAPTIC") {
            sortie[nom] = true;
            ++sorties;
        } else {
            sortie[nom] = false;
            ++entrees;
        }
    }

    long long o = 0;
    if (std::cin >> o) {
        for (long long i = 0; i < o; ++i) {
            std::string nom;
            std::string operation;
            if (!(std::cin >> nom >> operation)) {
                break;
            }
            const std::map<std::string, bool>::const_iterator it = sortie.find(nom);
            if (it == sortie.end()) {
                continue;
            }
            if (it->second && operation == "LIT") {
                std::cout << nom << " LIT UNE SORTIE" << '\n';
            } else if (!it->second && operation == "ECRIT") {
                std::cout << nom << " ECRIT UNE ENTREE" << '\n';
            }
        }
    }

    std::cout << "ENTREES " << entrees << '\n';
    std::cout << "SORTIES " << sorties << '\n';
    return 0;
}
