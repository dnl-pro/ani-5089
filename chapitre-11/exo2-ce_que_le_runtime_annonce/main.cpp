#include <iostream>
#include <set>
#include <string>

int main() {
    long long e = 0;
    if (!(std::cin >> e)) {
        return 0;
    }
    std::set<std::string> offertes;
    for (long long i = 0; i < e; ++i) {
        std::string extension;
        if (!(std::cin >> extension)) {
            break;
        }
        offertes.insert(extension);
    }

    long long f = 0;
    if (!(std::cin >> f)) {
        f = 0;
    }
    long long renoncees = 0;
    for (long long i = 0; i < f; ++i) {
        std::string fonction;
        std::string extension;
        if (!(std::cin >> fonction >> extension)) {
            break;
        }
        // Comparaison exacte, majuscules comprises.
        if (offertes.count(extension) != 0) {
            std::cout << fonction << " DISPONIBLE" << '\n';
        } else {
            std::cout << fonction << " RENONCEE" << '\n';
            ++renoncees;
        }
    }
    std::cout << "OFFERTES " << e << '\n';
    std::cout << "RENONCEES " << renoncees << '\n';
    return 0;
}
