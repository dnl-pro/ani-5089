#include <iostream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    long long fuites = 0;
    long long branches = 0;
    for (long long i = 0; i < n; ++i) {
        std::string fichier;
        std::string zone;
        long long b = 0;
        if (!(std::cin >> fichier >> zone >> b)) {
            break;
        }
        branches += b;

        std::string verdict = "OK";
        if (b > 0) {
            if (zone == "FABRIQUE") {
                if (b > 1) {
                    verdict = "TROP";
                }
            } else if (zone == "INIT") {
                if (b > 3) {
                    verdict = "TROP";
                }
            } else {
                // BOUCLE et SCENE : aucune condition admise.
                verdict = "A FUI";
                ++fuites;
            }
        }
        std::cout << fichier << ' ' << verdict << '\n';
    }
    std::cout << "FUITES " << fuites << '\n';
    std::cout << "BRANCHES " << branches << '\n';
    return 0;
}
