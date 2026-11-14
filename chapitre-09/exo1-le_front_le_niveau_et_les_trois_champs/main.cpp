#include <iostream>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    int precedent = 0;
    long long fronts = 0;
    long long niveaux = 0;

    for (long long image = 1; image <= n; ++image) {
        int presse = 0;
        int lie = 0;
        if (!(std::cin >> presse >> lie)) {
            break;
        }
        const int actif = lie != 0 ? 1 : 0;
        const int courant = (actif == 1 && presse != 0) ? 1 : 0;
        const int change = courant != precedent ? 1 : 0;
        precedent = courant;

        if (courant == 1 && change == 1) {
            ++fronts;
        }
        if (courant == 1) {
            ++niveaux;
        }
        std::cout << image << ' ' << courant << ' ' << change << ' ' << actif << '\n';
    }
    std::cout << "FRONTS " << fronts << '\n';
    std::cout << "NIVEAUX " << niveaux << '\n';
    return 0;
}
