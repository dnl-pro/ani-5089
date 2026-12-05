# Exo 1 : les trois directions

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

Les trois fonctions fixent la convention : `Avant() = (0, 0, −1)`, `Haut() = (0, 1, 0)`, `Droite() = (1, 0, 0)`. Le programme lit trois réels, les traite comme un point et affiche son produit scalaire avec chacune des trois directions (trois lignes, quatre décimales).

## Code

```cpp
// exo1 : les trois directions. Convention : main droite, x = droite, y = haut, -z = avant.
#include <cstdio>
#include <iostream>
struct V { double x, y, z; };
static V Avant() { return { 0.0, 0.0, -1.0 }; }
static V Haut() { return { 0.0, 1.0, 0.0 }; }
static V Droite() { return { 1.0, 0.0, 0.0 }; }
static double Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static double Net(double v) { return (v > -5e-5 && v < 5e-5) ? 0.0 : v; }
int main() {
	V p;
	if (!(std::cin >> p.x >> p.y >> p.z)) {
		std::fprintf(stderr, "attendu : trois reels\n");
		return 1;
	}
	std::printf("avant : %.4f\n", Net(Dot(p, Avant())));
	std::printf("haut : %.4f\n", Net(Dot(p, Haut())));
	std::printf("droite : %.4f\n", Net(Dot(p, Droite())));
	return 0;
}
```

## Résultats

**Point (1, 2, 3)**

Entrée : `1 2 3`

```
avant : -3.0000
haut : 2.0000
droite : 1.0000
```

**Point (0.5, −1, 2)**

Entrée : `0.5 -1 2`

```
avant : -2.0000
haut : -1.0000
droite : 0.5000
```

Lecture : le produit scalaire avec une direction unitaire est la coordonnée du point sur cette direction. Le point (1, 2, 3) est à 1 à droite, 2 en haut, et 3 *derrière* (donc −3 vers l'avant, puisque l'avant est −z).
