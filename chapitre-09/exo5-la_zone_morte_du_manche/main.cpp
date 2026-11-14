#include <iostream>

int main() {
    long long seuil = 0;
    long long maximum = 0;
    long long n = 0;
    if (!(std::cin >> seuil >> maximum >> n)) {
        return 0;
    }

    const long long course = 1000 - seuil;
    long long morts = 0;

    for (long long tour = 0; tour < n; ++tour) {
        long long valeur = 0;
        if (!(std::cin >> valeur)) {
            break;
        }
        const long long absolue = valeur < 0 ? -valeur : valeur;

        long long vitesse = 0;
        if (absolue < seuil) {
            ++morts;
        } else {
            const long long reste = absolue - seuil;
            if (course > 0) {
                vitesse = maximum * reste * reste / (course * course);
            } else {
                vitesse = maximum;
            }
            if (valeur < 0) {
                vitesse = -vitesse;
            }
        }
        std::cout << vitesse << '\n';
    }
    std::cout << "MORTS " << morts << '\n';
    return 0;
}
