# Exo 10 : les trois espaces, dessinés

Sans code. Hypothèses du dessin : l'utilisateur est debout, les yeux à **1,70 m** du sol, il regarde vers l'avant. La table est devant lui, son **plateau à 0,80 m** du sol, au centre à **1,0 m** devant lui. Convention : x = droite, y = haut, z = vers l'arrière (l'avant est −z).

Les trois espaces :

- **Espace du monde** : l'origine est un point fixe de la salle, ici au sol, dans le coin du fond. C'est le repère de la scène.
- **Espace de suivi (ou local)** : l'origine est au sol, à l'endroit où l'utilisateur s'est placé au lancement de la session (la calibration du casque). Il ne bouge plus ensuite.
- **Espace de vue** : l'origine est **entre les yeux** et les axes suivent la tête. Il bouge à chaque image.

## Le dessin (vue de côté : l'avant de l'utilisateur est à gauche)

```
 y (haut)
  ^
  |                                         O   yeux, 1,70 m : ORIGINE de l'espace de VUE
  |                                        -|-
  |      plateau, 0,80 m                    |
  |      ______________                    ( )
  |     |    table     |                   | |
  |     |              |                   | |
  +-----+------+-------+-------------------+-+------> z (vers l'arriere)
  ^            ^                           ^
  MONDE        centre de la table          SUIVI : origine au sol, la ou
  origine      z = 2,0                     l'utilisateur s'est tenu (z = 3,0)
  (coin du fond, au sol, z = 0)
```

(L'utilisateur est à z = 3,0 m du mur du fond ; la table est à 1,0 m devant lui, donc à z = 2,0 m.)

## Où est la table dans chacun des trois espaces

Le plateau est le même objet physique : seule la façon de le nommer change.

| Espace | Origine | Table (centre du plateau) |
|---|---|---|
| Monde | coin du fond, au sol | (2,0 ; 0,80 ; 2,0) (l'utilisateur est en x = 2,0, z = 3,0) |
| Suivi | au sol, là où l'utilisateur s'est tenu | (0 ; 0,80 ; −1,0) : à 1 m devant, 0,80 m au-dessus du sol |
| Vue | entre les yeux | (0 ; −0,90 ; −1,0) : à 1 m devant et **0,90 m en dessous** des yeux (0,80 − 1,70) |

Si l'utilisateur avance de 0,5 m vers la table, la table ne bouge ni dans le monde ni dans le suivi, mais dans l'espace de vue elle passe de z = −1,0 à z = −0,5 : c'est la matrice de vue, recalculée à chaque image, qui fait ce changement.

Le dessin peut aussi être refait à la main sur une feuille à partir de ce schéma.
