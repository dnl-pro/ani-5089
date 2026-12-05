# Demo 2 : l'inversion qui ment

## La matrice dégénérée

Une matrice de caméra (position (2, 1.6, 3), rotation de 30° autour de y) à laquelle on ajoute une échelle de 0 sur l'axe y : `T * R * S`, avec `S = diag(1, 0, 1, 1)`.

```
  0.866   0.000   0.500   2.000
  0.000   0.000   0.000   1.600
 -0.500   0.000   0.866   3.000
  0.000   0.000   0.000   1.000
```

## Ce que l'inversion générale a répondu

Inversion par cofacteurs divisés par le déterminant. Quand le déterminant est nul, elle rend l'identité, sans rien dire :

```
determinant : 0
  1.000   0.000   0.000   0.000
  0.000   1.000   0.000   0.000
  0.000   0.000   1.000   0.000
  0.000   0.000   0.000   1.000
message : aucun (pas de code d'erreur, pas de journal)
```

Rien ne signale l'échec : la fonction rend une matrice parfaitement valide, qui est fausse. (Contrôle : pour une caméra saine, `M * M^-1` rend bien l'identité, déterminant 1.)

## Question 1 : pourquoi non inversible ?

Le déterminant est **0**. Géométriquement, l'échelle de 0 sur y écrase tout l'espace sur un plan : plusieurs points d'origine donnent le même point d'arrivée, donc on ne peut pas revenir en arrière. Algébriquement, la deuxième ligne de la partie 3×3 est entièrement nulle, donc `det = 0` (ici `det = 1 × 0 × 1 = 0` pour l'échelle, et la rotation et la translation n'y changent rien).

## Question 2 : ce que ça donne dans un casque

La matrice de vue est l'inverse de la matrice de la caméra. Si cette matrice devient dégénérée (une échelle qui tombe à 0 par erreur dans un calcul, par exemple), la vue devient l'identité : la caméra est collée à l'origine du monde, qui regarde droit devant, et elle ne bouge plus avec la tête. L'utilisateur voit alors le monde figé par rapport à sa tête, comme collé à son visage : il tourne la tête, et la scène tourne avec lui au lieu de rester en place. Le casque ne plante pas, l'image s'affiche à la bonne cadence. Les yeux disent « je bouge », l'oreille interne dit « je bouge », et l'image dit « je ne bouge pas » : ce désaccord rend malade en quelques secondes, et cela dure tant que la matrice reste dégénérée (chaque image, soit 13,9 ms à 72 Hz, jusqu'à ce que quelqu'un s'en aperçoive).

Pourquoi c'est plus grave qu'un plantage : un programme qui s'arrête dit où chercher (la ligne, la pile d'appels, le dernier message). Ici le programme continue, ne journalise rien, et rend une réponse qui a l'air valide. Aucun outil ne signale la faute, et l'utilisateur est la première personne à la découvrir, avec son corps.

## Ce que je ferais pour qu'il parle

- Dans l'inversion : tester le déterminant et le dire. La fonction rend un échec (un booléen ou un code d'erreur) au lieu d'une identité silencieuse, et la valeur du déterminant est journalisée.
- Sur la caméra : une assertion en développement (`|det| > seuil`) qui arrête le programme au point de la faute, et en production un journal avec l'image concernée et la dernière matrice valide.
- Garder la dernière bonne matrice de vue et l'utiliser quand l'inversion échoue : la scène reste stable pendant qu'on cherche, et un compteur d'échecs visible dans le débogage montre qu'il se passe quelque chose.
- Un test automatique qui construit une matrice dégénérée et vérifie que la fonction ne ment pas.
