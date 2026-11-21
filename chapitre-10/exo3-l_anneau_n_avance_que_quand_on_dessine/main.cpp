#include <iostream>

int main() {
    long long images = 0;
    long long n = 0;
    if (!(std::cin >> images >> n)) {
        return 0;
    }
    if (images < 1) {
        images = 1;
    }

    long long suivant = 0;
    long long rendues = 0;
    long long fins = 0;

    for (long long trame = 1; trame <= n; ++trame) {
        int dessine = 0;
        if (!(std::cin >> dessine)) {
            break;
        }

        if (dessine != 0) {
            std::cout << trame << " OUI 1 " << suivant << '\n';
            suivant = (suivant + 1) % images;
            ++rendues;
        } else {
            std::cout << trame << " NON 0 -" << '\n';
        }
        // La fin de trame est appelee a chaque trame, meme sans rendu.
        ++fins;
    }
    std::cout << "RENDUES " << rendues << '\n';
    std::cout << "FINS " << fins << '\n';
    return 0;
}
