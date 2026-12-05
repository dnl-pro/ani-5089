# Exo 11 : le monde à la mauvaise échelle

## Le programme

Il lit un facteur d'échelle et affiche les dimensions (en mètres) d'une salle et de son mobilier, multipliées par ce facteur.

```cpp
// exo11 : le monde a la mauvaise echelle. Affiche les dimensions d'une salle et de son mobilier
// (en metres) multipliees par un facteur lu a l'entree.
#include <cstdio>
#include <iostream>
int main() {
	double k;
	if (!(std::cin >> k) || k <= 0.0) {
		std::fprintf(stderr, "attendu : un facteur d'echelle strictement positif\n");
		return 1;
	}
	std::printf("facteur : %.2f\n", k);
	std::printf("salle : %.2f x %.2f x %.2f\n", 4.0 * k, 4.0 * k, 2.5 * k);
	std::printf("porte : %.2f x %.2f\n", 0.9 * k, 2.0 * k);
	std::printf("table : %.2f x %.2f x %.2f\n", 1.2 * k, 0.6 * k, 0.75 * k);
	std::printf("chaise (assise) : %.2f de haut\n", 0.45 * k);
	return 0;
}
```

## Résultats pour trois facteurs

Facteur 0,5 :

```
facteur : 0.50
salle : 2.00 x 2.00 x 1.25
porte : 0.45 x 1.00
table : 0.60 x 0.30 x 0.38
chaise (assise) : 0.23 de haut
```

Facteur 1 :

```
facteur : 1.00
salle : 4.00 x 4.00 x 2.50
porte : 0.90 x 2.00
table : 1.20 x 0.60 x 0.75
chaise (assise) : 0.45 de haut
```

Facteur 2 :

```
facteur : 2.00
salle : 8.00 x 8.00 x 5.00
porte : 1.80 x 4.00
table : 2.40 x 1.20 x 1.50
chaise (assise) : 0.90 de haut
```

## Les trois descriptions

La salle a été montrée à trois personnes, avec trois facteurs différents, sans leur dire lequel : ce sont les mêmes trois témoins que dans la démo 4 de ce chapitre (c'est la même enquête).

- **Facteur 0,5** : « La salle paraît assez petite, comme une petite pièce. La table semble basse et l'espace paraît serré. »
- **Facteur 1,0** : « La salle paraît normale. Les dimensions semblent cohérentes avec une vraie salle de travail. »
- **Facteur 2,0** : « La salle paraît très grande. La table semble énorme et les distances entre les objets paraissent importantes. »

Chaque témoin a jugé l'échelle dans le bon sens, avec la table et les distances comme repères : le corps compare à ce qu'il connaît, pas à des chiffres.
