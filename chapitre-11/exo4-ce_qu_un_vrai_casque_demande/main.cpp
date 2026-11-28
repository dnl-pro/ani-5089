#include <iostream>
#include <string>

int main() {
    long long echelle = 0;
    long long budget = 0;
    long long n = 0;
    if (!(std::cin >> echelle >> budget >> n)) {
        return 0;
    }

    long long tiennent = 0;
    long long economises = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long largeur = 0;
        long long hauteur = 0;
        if (!(std::cin >> nom >> largeur >> hauteur)) {
            break;
        }

        // Chaque dimension est tronquee separement.
        const long long lr = largeur * echelle / 1000;
        const long long hr = hauteur * echelle / 1000;
        // Deux yeux.
        const long long total = lr * hr * 2;
        const long long plein = largeur * hauteur * 2;

        const bool tient = (total <= budget);
        if (tient) {
            ++tiennent;
        }
        economises += plein - total;

        std::cout << nom << ' ' << lr << ' ' << hr << ' ' << total << ' '
                  << (tient ? "TIENT" : "DEPASSE") << '\n';
    }
    std::cout << "TIENNENT " << tiennent << '\n';
    std::cout << "ECONOMISES " << economises << '\n';
    return 0;
}
