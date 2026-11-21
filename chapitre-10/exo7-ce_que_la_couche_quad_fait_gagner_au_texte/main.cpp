#include <iostream>
#include <string>

int main() {
    long long rendu = 0;
    long long deformation = 0;
    long long reprojection = 0;
    long long seuil = 0;
    long long n = 0;
    if (!(std::cin >> rendu >> deformation >> reprojection >> seuil >> n)) {
        return 0;
    }

    long long gagnes = 0;
    long long perdus = 0;
    for (long long i = 0; i < n; ++i) {
        std::string nom;
        long long pixels = 0;
        if (!(std::cin >> nom >> pixels)) {
            break;
        }

        // Trois etapes dans la scene : multiplier, diviser par 1000, tronquer.
        long long scene = pixels;
        scene = scene * rendu / 1000;
        scene = scene * deformation / 1000;
        scene = scene * reprojection / 1000;

        // En couche quad, le texte garde ses pixels d'origine.
        const long long quad = pixels;

        const bool lisibleScene = (scene >= seuil);
        const bool lisibleQuad = (quad >= seuil);

        std::cout << nom << ' ' << scene << ' ' << quad << ' '
                  << (lisibleScene ? "LISIBLE" : "FLOU") << ' '
                  << (lisibleQuad ? "LISIBLE" : "FLOU") << '\n';

        if (!lisibleScene && lisibleQuad) {
            ++gagnes;
        }
        if (lisibleScene && !lisibleQuad) {
            ++perdus;
        }
    }
    std::cout << "GAGNES " << gagnes << '\n';
    std::cout << "PERDUS " << perdus << '\n';
    return 0;
}
