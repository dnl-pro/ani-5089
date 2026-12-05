# Demo 3 : le tour complet à l'envers

## Le cas

Une orientation (rotation de 0,3 rad autour de y) et la suivante, 0,01 rad plus loin (0,57°), une image plus tard (dt = 1/72 s). La deuxième est donnée avec le signe opposé du quaternion : `q` et `-q` sont la même orientation, mais le calcul ne le sait pas.

La rotation relative est `d = conj(a) * b`. Son angle est `2 * atan2(|vecteur|, w)` et la vitesse angulaire est `axe * angle / dt`.

## Sans le chemin court

```
sans chemin court : angle 6.2732 rad, omega (0.000, -451.669, 0.000) rad/s, |omega| 451.669 rad/s
```

Comme `w` de `d` est négatif (≈ -cos(0,005)), l'angle sort à 2π − 0,01 = 6,2732 rad : le calcul lit un delta minuscule comme un tour presque complet, dans l'autre sens. La vitesse est de 451,7 rad/s alors qu'on attendait 0,72 rad/s, soit 627 fois trop.

## Les trois lignes

```cpp
if (d.w < 0) {
    d = { -d.w, -d.x, -d.y, -d.z };
}
```

Si `w` est négatif, on prend l'autre quaternion de la même rotation (`-d`), celui qui passe par le chemin court (angle ≤ π).

## Avec le chemin court

```
avec chemin court  : angle 0.0100 rad, omega (-0.000, 0.720, -0.000) rad/s, |omega| 0.720 rad/s
attendu : 0.0100 rad en 0.01389 s = 0.720 rad/s
```

L'angle est revenu à 0,01 rad et la vitesse à 0,720 rad/s, la valeur attendue. Les deux calculs partent des mêmes quaternions : la seule différence est ces trois lignes.

## Pourquoi c'est grave

Une vitesse de 451 rad/s envoyée à un filtre, à une prédiction de la tête ou à un amortissement fait tourner la vue de plusieurs tours en une image, ou bascule une caméra qui suit la tête. Aucune erreur n'est signalée : les quaternions `q` et `-q` sont tous les deux valides.
