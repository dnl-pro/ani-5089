#include <iostream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    long long refusees = 0;
    long long averties = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        int commence = 0;
        int dessine = 0;
        int gauche = 0;
        int droite = 0;
        if (!(std::cin >> nom >> commence >> dessine >> gauche >> droite)) {
            break;
        }

        std::string verdict;
        if (commence == 0) {
            verdict = "REFUSEE";
            ++refusees;
        } else {
            const bool g = (gauche != 0);
            const bool d = (droite != 0);
            if (dessine == 0) {
                verdict = (g || d) ? "COUCHE SANS RENDU" : "OK";
            } else if (g && d) {
                verdict = "OK";
            } else if (!g && !d) {
                verdict = "SOUMISSION VIDE";
            } else if (!g) {
                verdict = "OEIL NOIR G";
            } else {
                verdict = "OEIL NOIR D";
            }
            if (verdict != "OK") {
                ++averties;
            }
        }
        std::cout << nom << ' ' << verdict << '\n';
    }
    std::cout << "REFUSEES " << refusees << '\n';
    std::cout << "AVERTIES " << averties << '\n';
    return 0;
}
