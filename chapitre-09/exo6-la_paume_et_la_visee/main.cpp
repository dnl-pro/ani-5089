#include <iostream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    long long fautes = 0;

    for (long long i = 0; i < n; ++i) {
        std::string nom;
        std::string intention;
        std::string pose;
        if (!(std::cin >> nom >> intention >> pose)) {
            break;
        }

        std::string verdict = "OK";
        if (intention == "TENIR" && pose == "AIM") {
            verdict = "FLOTTE";
        } else if (intention == "POINTER" && pose == "GRIP") {
            verdict = "PART DE TRAVERS";
        }
        if (verdict != "OK") {
            ++fautes;
        }
        std::cout << nom << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    return 0;
}
