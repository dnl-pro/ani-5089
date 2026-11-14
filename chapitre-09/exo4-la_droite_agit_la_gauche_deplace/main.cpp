#include <iostream>
#include <set>
#include <sstream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    std::string reste;
    std::getline(std::cin, reste);

    // Les usages connus. MENU et MOVE sont a gauche, sans suffixe.
    const std::set<std::string> droite = { "SELECT", "GRAB", "AIM_POSE", "GRIP_POSE",
                                           "HAPTIC", "MOVE_RIGHT" };
    const std::set<std::string> gauche = { "MENU", "MOVE", "SELECT_LEFT", "GRAB_LEFT",
                                           "AIM_POSE_LEFT", "GRIP_POSE_LEFT",
                                           "HAPTIC_LEFT" };

    long long deuxMains = 0;
    long long lues = 0;

    while (lues < n && std::getline(std::cin, reste)) {
        std::istringstream mots(reste);
        std::string nom;
        if (!(mots >> nom)) {
            continue;
        }
        ++lues;

        long long aDroite = 0;
        long long aGauche = 0;
        std::string usage;
        while (mots >> usage) {
            if (droite.count(usage) > 0) {
                ++aDroite;
            } else if (gauche.count(usage) > 0) {
                ++aGauche;
            }
        }

        const bool deux = aDroite > 0 && aGauche > 0;
        if (deux) {
            ++deuxMains;
        }
        std::cout << nom << ' ' << aDroite << ' ' << aGauche << ' '
                  << (deux ? "DEUX MAINS" : "UNE MAIN") << '\n';
    }
    std::cout << "DEUX MAINS " << deuxMains << '\n';
    return 0;
}
