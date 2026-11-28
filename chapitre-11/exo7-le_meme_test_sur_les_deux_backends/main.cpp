#include <iostream>
#include <string>

int main() {
    long long tolerance = 0;
    long long n = 0;
    if (!(std::cin >> tolerance >> n)) {
        return 0;
    }

    long long divergents = 0;
    long long lues = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long sim = 0;
        long long casque = 0;
        if (!(std::cin >> nom >> sim >> casque)) {
            break;
        }
        ++lues;

        long long ecart = sim - casque;
        if (ecart < 0) {
            ecart = -ecart;
        }

        // L'ecart nul est traite avant la tolerance.
        const char* verdict = "DIVERGE";
        if (ecart == 0) {
            verdict = "IDENTIQUE";
        } else if (ecart <= tolerance) {
            verdict = "TOLERE";
        } else {
            ++divergents;
        }
        std::cout << nom << ' ' << ecart << ' ' << verdict << '\n';
    }
    const int prouve = (lues > 0 && divergents == 0) ? 1 : 0;
    std::cout << "DIVERGENTS " << divergents << '\n';
    std::cout << "PROUVE " << prouve << '\n';
    return 0;
}
