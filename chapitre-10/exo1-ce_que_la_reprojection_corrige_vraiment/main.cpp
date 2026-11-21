#include <iostream>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    long long justes = 0;
    long long pires = 0;

    for (long long i = 0; i < n; ++i) {
        long long rendu = 0;
        long long reel = 0;
        long long soumis = 0;
        if (!(std::cin >> rendu >> reel >> soumis)) {
            break;
        }

        const long long sans = rendu - reel;
        const long long avec = rendu - soumis;
        const long long absSans = sans < 0 ? -sans : sans;
        const long long absAvec = avec < 0 ? -avec : avec;

        const char* verdict = nullptr;
        if (avec == 0) {
            verdict = "JUSTE";
            ++justes;
        } else if (absAvec < absSans) {
            verdict = "PARTIEL";
        } else if (absAvec == absSans) {
            verdict = "SANS EFFET";
        } else {
            verdict = "PIRE";
            ++pires;
        }
        std::cout << "SANS " << sans << " AVEC " << avec << ' ' << verdict << '\n';
    }
    std::cout << "JUSTES " << justes << '\n';
    std::cout << "PIRES " << pires << '\n';
    return 0;
}
