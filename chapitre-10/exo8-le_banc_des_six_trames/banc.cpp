#include <cmath>
#include <iostream>

#include "couches.h"

// Anneau d'images : l'index n'avance que quand une image est empruntee.
class Anneau {
public:
    explicit Anneau(int nombreImages) : nombre_(nombreImages < 1 ? 1 : nombreImages) {}

    int Emprunter() {
        const int courant = index_;
        index_ = (index_ + 1) % nombre_;
        return courant;
    }

private:
    int nombre_;
    int index_ = 0;
};

// Petit simulateur de la boucle de trame : attendre, commencer, finir.
class Trame {
public:
    void Attendre() { ++attentes_; }
    void Commencer() { ++debuts_; }
    void Finir(const CoucheProjection* couches, int nombreCouches) {
        ++fins_;
        soumises_ = nombreCouches;
        (void)couches;
    }

    int Fins() const { return fins_; }
    int Soumises() const { return soumises_; }

private:
    int attentes_ = 0;
    int debuts_ = 0;
    int fins_ = 0;
    int soumises_ = 0;
};

static Quaternion RotationY(float degres) {
    const float rad = degres * 3.14159265f / 180.0f;
    Quaternion q;
    q.x = 0.0f;
    q.y = std::sin(rad * 0.5f);
    q.z = 0.0f;
    q.w = std::cos(rad * 0.5f);
    return q;
}

int main() {
    const int nombreTrames = 6;
    const int nombreImages = 3;

    Anneau anneau(nombreImages);
    Trame trame;
    long long rendues = 0;

    for (int numero = 1; numero <= nombreTrames; ++numero) {
        trame.Attendre();
        trame.Commencer();

        // Les trames 3 et 4 : casque pose, rien a dessiner.
        const bool onRend = (numero != 3 && numero != 4);

        CoucheProjection couche;
        int nombreCouches = 0;
        int indexImage = -1;

        if (onRend) {
            // La tete tourne d'un degre par trame.
            const Quaternion pose = RotationY(static_cast<float>(numero));
            couche.espace = Espace::Stage;
            indexImage = anneau.Emprunter();
            for (int oeil = 0; oeil < 2; ++oeil) {
                couche.vues[oeil].orientation = pose;
                couche.vues[oeil].indexImage = indexImage;
            }
            nombreCouches = 1;
            ++rendues;
        }

        // La fin de trame est appelee a chaque tour, hors du test de rendu.
        trame.Finir(onRend ? &couche : nullptr, nombreCouches);

        std::cout << numero << ' ' << (onRend ? "OUI" : "NON") << ' '
                  << trame.Soumises() << ' ';
        if (onRend) {
            std::cout << indexImage;
        } else {
            std::cout << '-';
        }
        std::cout << '\n';
    }

    std::cout << "RENDUES " << rendues << '\n';
    std::cout << "FINS " << trame.Fins() << '\n';
    return 0;
}
