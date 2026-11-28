#include <iostream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    long long casques = 0;
    long long replis = 0;
    long long refus = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        int env = 0;
        int loader = 0;
        int direct = 0;
        int sim = 0;
        if (!(std::cin >> nom >> env >> loader >> direct >> sim)) {
            break;
        }

        // Ordre exact : ENV, LOADER, DIRECT, SIM. Le premier qui aboutit gagne.
        const char* chemin = "AUCUN";
        if (env != 0) {
            chemin = "ENV";
            ++casques;
        } else if (loader != 0) {
            chemin = "LOADER";
            ++casques;
        } else if (direct != 0) {
            chemin = "DIRECT";
            ++casques;
        } else if (sim != 0) {
            chemin = "SIM";
            ++replis;
        } else {
            ++refus;
        }
        std::cout << nom << ' ' << chemin << '\n';
    }
    std::cout << "CASQUES " << casques << '\n';
    std::cout << "REPLIS " << replis << '\n';
    std::cout << "REFUS " << refus << '\n';
    return 0;
}
