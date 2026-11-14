#include <iostream>
#include <set>
#include <string>
#include <vector>

int main() {
    long long a = 0;
    if (!(std::cin >> a)) {
        return 0;
    }

    std::vector<std::string> noms;
    std::vector<std::string> usages;
    for (long long i = 0; i < a; ++i) {
        std::string nom;
        std::string usage;
        if (!(std::cin >> nom >> usage)) {
            break;
        }
        noms.push_back(nom);
        usages.push_back(usage);
    }

    long long l = 0;
    std::set<std::string> fournis;
    if (std::cin >> l) {
        for (long long i = 0; i < l; ++i) {
            std::string usage;
            if (!(std::cin >> usage)) {
                break;
            }
            fournis.insert(usage);
        }
    }

    long long mortes = 0;
    for (std::size_t i = 0; i < noms.size(); ++i) {
        const bool active = fournis.count(usages[i]) > 0;
        if (!active) {
            ++mortes;
        }
        std::cout << noms[i] << ' ' << (active ? "ACTIVE" : "MORTE") << '\n';
    }
    std::cout << "MORTES " << mortes << '\n';
    return 0;
}
