#include <iostream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    long long casques = 0;
    long long hybrides = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        int casque = 0;
        int carte = 0;
        int logiciel = 0;
        int nettoie = 0;
        if (!(std::cin >> nom >> casque >> carte >> logiciel >> nettoie)) {
            break;
        }

        // Trois niveaux dans l'ordre : CASQUE, CARTE, LOGICIEL.
        const char* niveau = "AUCUN";
        int descentes = 3;
        if (casque != 0) {
            niveau = "CASQUE";
            descentes = 0;
            ++casques;
        } else if (carte != 0) {
            niveau = "CARTE";
            descentes = 1;
        } else if (logiciel != 0) {
            niveau = "LOGICIEL";
            descentes = 2;
        }

        // Hybride : au moins une descente, et le nettoyage n'a pas ete fait.
        const bool hybride = (descentes >= 1 && nettoie == 0);
        if (hybride) {
            ++hybrides;
        }

        std::cout << nom << ' ' << niveau << ' ' << descentes << ' '
                  << (hybride ? "HYBRIDE" : "PROPRE") << '\n';
    }
    std::cout << "CASQUES " << casques << '\n';
    std::cout << "HYBRIDES " << hybrides << '\n';
    return 0;
}
