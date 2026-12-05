# Demo 1 : les deux ordres

## Le geste

Objet : un telephone posé sur la table, une marque au point de départ. Au départ il regarde vers l'avant (axe y de la table, x vers la droite). « Avancer » = 20 cm, « tourner » = un quart de tour vers la gauche.

| Geste | Arrivée de l'objet |
|---|---|
| A. tourner d'un quart de tour, puis avancer de 20 cm (dans le sens où il regarde maintenant) | 20 cm à gauche de la marque, regard vers la gauche : (-20, 0) |
| B. avancer de 20 cm, puis tourner d'un quart de tour (sur place) | 20 cm devant la marque, regard vers la gauche : (0, 20) |

Les deux gestes finissent avec le même regard (vers la gauche) mais pas au même endroit : les deux opérations ne commutent pas.

## Le même calcul en code

Programme (2D, vecteur colonne `M * v`, la matrice la plus à droite s'applique d'abord) :

```cpp
const M R = { 0, -1, 1, 0, 0, 0 }; // quart de tour a gauche
const M T = { 1, 0, 0, 1, 0, 20 }; // avancer de 20 selon y
const M cas[2] = { mul(T, R), mul(R, T) };
```

Résultats collés :

```
T * R : position (0, 20), nez (-1, 20)
R * T : position (-20, 0), nez (-21, 0)
```

Le nez est un point 1 cm devant l'objet : (-1, 20) − (0, 20) = (-1, 0) et (-21, 0) − (-20, 0) = (-1, 0), donc dans les deux cas l'objet regarde vers la gauche.

## Laquelle écrit `T * R` et laquelle écrit `R * T` ?

- `T * R` : on applique `R` d'abord (tourner sur place), puis `T` (avancer de 20 le long de l'axe y de la table). Résultat (0, 20) : c'est le geste B (avancer puis tourner sur place donne la même position).
- `R * T` : on applique `T` d'abord (avancer de 20), puis `R` fait tourner tout le résultat autour de la marque de départ. Résultat (-20, 0) : c'est le geste A (tourner puis avancer dans le sens où l'on regarde).

Ce qui prête à confusion : on lit une matrice de droite à gauche (la plus à droite agit en premier sur les points), alors que le geste de la main se raconte de gauche à droite. Le geste « tourner puis avancer dans mon propre sens » s'écrit donc `R * T` (la rotation est écrite à gauche, mais elle agit en dernier sur la position) ; ce qui s'écrit `T * R` est « tourner puis avancer le long d'un axe qui ne tourne pas », ou encore « avancer puis tourner sur place ». L'erreur la plus fréquente est de lire `T * R` comme « translater puis tourner » : c'est l'inverse.

## Ce que ça change pour la suite

Dans le moteur, `Translate(centre) * Scale(taille)` met d'abord l'objet à sa taille, puis le déplace : c'est la bonne écriture. `Scale * Translate` déplacerait d'abord l'objet puis multiplierait aussi sa position par l'échelle.
