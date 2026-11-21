#pragma once

// Couches du banc : une couche de projection porte l'espace dans lequel
// la pose est exprimee, et une vue par oeil.

enum class Espace {
    Stage,
    Local
};

struct Quaternion {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;
};

struct VueOeil {
    Quaternion orientation;
    float champDegres = 90.0f;
    int indexImage = -1;   // image de l'anneau empruntee pour cet oeil
};

struct CoucheProjection {
    Espace espace = Espace::Stage;
    VueOeil vues[2];       // vues[0] = oeil gauche, vues[1] = oeil droit
};
