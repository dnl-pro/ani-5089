# Demo 3 : le doigt et le mur

## Expérience

L'expérience a été réalisée avec plusieurs personnes de la classe. À environ **30 cm**, chacun place un doigt devant lui, fixe un mur derrière et regarde alternativement avec l'œil gauche puis l'œil droit : le doigt semble se déplacer par rapport à l'arrière-plan. La même expérience est refaite à environ **3 m**.

## Observations

À 30 cm, le déplacement apparent du doigt est important. À 3 m, il est beaucoup plus faible. (Je n'ai pas mesuré les sauts en centimètres, seulement leur ordre de grandeur.)

## Qu'est-ce qu'il faudrait dessiner deux fois ?

La **scène**, une fois par œil. Chaque œil est à un endroit différent (environ 6,5 cm d'écart) et voit le doigt devant le mur à un endroit différent. Si l'on ne dessinait l'image qu'une fois, les deux yeux recevraient la même image, il n'y aurait aucun écart entre les deux vues, donc pas de profondeur.

## Comment le saut peut-il changer alors que l'écart entre les yeux est le même ?

Le saut apparent est un **angle**, et il dépend de la **distance** : plus l'objet est proche, plus ses deux lignes de vue (une par œil) font un grand angle entre elles. Avec un écart `e` entre les yeux, un doigt à la distance `d` et un mur à la distance `D`, le doigt saute d'un angle `e × (1/d − 1/D)` radians, soit `e × (D − d) / d` mètres sur le mur.

| Doigt à | Mur à | Angle du saut | Saut sur le mur |
|---|---|---|---|
| 0,30 m | 3 m | 11,2° | 58,5 cm |
| 3 m | 6 m | 0,62° | 6,5 cm |

(`e` = 6,5 cm ; valeurs calculées, pas mesurées. Mur très lointain : l'angle tend vers `e / d`, soit 12,4° à 0,30 m et 1,24° à 3 m.) Dix fois plus loin donne un saut environ dix fois plus petit : l'écart entre les yeux est le même, mais l'angle sous lequel on le voit depuis l'objet a beaucoup changé.

## Le dessin (vue de dessus, pas à l'échelle)

```
 mur  --*-------------------*--
        | vu par l'oeil D   | vu par l'oeil G
        \                   /
         \                 /
          \               /
           \             /
            \           /
             \         /
              \       /
               \     /
                \   /
         doigt   X     <- les deux lignes de vue se croisent au doigt,
                / \       puis s'ecartent jusqu'au mur
               /   \
              /     \
          oeil G   oeil D          ecart des yeux : 6,5 cm
```

Pour le doigt à 3 m, on redessine la même figure avec le doigt beaucoup plus loin des yeux : les deux lignes de vue sont presque parallèles, elles touchent le mur presque au même endroit, et le saut est petit.
