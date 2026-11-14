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
        if (!(std::cin >> presse)) {
            break;
        }
        const int courant = presse != 0 ? 1 : 0;
        if (courant == 1 && precedent == 0) {
            ++fronts;
        }
        if (courant == 1) {
            ++niveaux;
        }
        precedent = courant;
    }

    std::cout << "BALLES FRONT " << fronts << '\n';
    std::cout << "BALLES NIVEAU " << niveaux << '\n';
    std::cout << "TENU NIVEAU " << niveaux << '\n';
    std::cout << "TENU FRONT " << fronts << '\n';
    return 0;
}
