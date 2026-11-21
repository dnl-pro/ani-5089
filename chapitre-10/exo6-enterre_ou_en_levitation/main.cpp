#include <iostream>
#include <string>

int main() {
    long long hauteur = 0;
    long long n = 0;
    if (!(std::cin >> hauteur >> n)) {
        return 0;
    }
    long long decalees = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        std::string pose;
        std::string couche;
        if (!(std::cin >> nom >> pose >> couche)) {
            break;
        }

        long long decalage = 0;
        std::string verdict = "OK";
        if (pose != couche) {
            if (pose == "STAGE") {
                // Pose en STAGE, couche en LOCAL : la scene monte.
                decalage = hauteur;
                verdict = "LEVITATION";
            } else {
                // Pose en LOCAL, couche en STAGE : la scene descend.
                decalage = -hauteur;
                verdict = "ENTERRE";
            }
            ++decalees;
        }
        std::cout << nom << ' ' << decalage << ' ' << verdict << '\n';
    }
    std::cout << "DECALEES " << decalees << '\n';
    return 0;
}
