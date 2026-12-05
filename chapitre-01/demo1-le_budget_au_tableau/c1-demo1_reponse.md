# Demo 1 : le budget au tableau

## Le premier jet

Mon premier jet, fait de mémoire avant toute recherche, est la photo de ce dossier : `WhatsApp Image 2026-09-23 at 18.01.44.jpeg`.

## Le budget de 20 ms, à l'échelle après recherche (1 caractère = 0,5 ms)

```
0         5        10        15        20 ms
|---------|---------|---------|---------|
[ca][t][     mon code (CPU + GPU)    ][co][  affichage  ]
 2   1             9,5                 2        5,5
```

| Étape | Valeur retenue |
|---|---|
| Capteur (IMU, suivi de la tête) | 2 ms |
| Transport de la pose vers le programme | 1 ms |
| Mon code (simulation + dessin, CPU et GPU ensemble) | 9,5 ms |
| Compositeur (correction de position, distorsion des lentilles) | 2 ms |
| Affichage (la moitié d'un balayage de 11,1 ms à 90 Hz) | 5,5 ms |
| **Total** | **20 ms** |

## Sources

Je n'ai pas trouvé de source donnant ce découpage en cinq étapes tout fait : les valeurs sont mon allocation, construite à partir de points sourcés, pas des mesures.

- Environ 20 ms de la mesure de mouvement au photon peuvent passer inaperçus en réalité virtuelle ; une donnée d'IMU est âgée d'environ 1 ms : [DAQRI, « Motion-to-photon latency in mobile AR and VR »](https://medium.com/@DAQRI/motion-to-photon-latency-in-mobile-ar-and-vr-99f82c480926).
- Un pipeline synchronisé coûte environ une image entre la pose et l'écran, un pipeline avec file d'attente peut ajouter jusqu'à trois images, la correction tardive de l'orientation ramène la latence d'orientation à environ 3 ms : [Meta, « Optimizing VR Graphics with Late Latching »](https://developers.meta.com/vr/blog/optimizing-vr-graphics-with-late-latching/).
- Durée d'une image : 1000 / 90 = 11,1 ms à 90 Hz, 1000 / 72 = 13,9 ms à 72 Hz (calcul).

## Combien de millisecondes reste-t-il pour mon code ?

Environ **9 à 10 ms**, CPU et GPU ensemble, soit un peu moins d'une image à 90 Hz (11,1 ms). Le CPU seul en a encore moins.

## Ce nombre est-il une moyenne ou un plafond ?

**Un plafond** : si mon code dépasse le budget sur 1 image sur 20, l'image n'est pas prête à l'échéance, le compositeur réaffiche l'ancienne image corrigée, et à 90 Hz cela fait 4,5 saccades par seconde, ressenties dans le corps même si la moyenne est excellente. Je règle donc ma boucle sur la **pire image** (maximum, centile élevé), pas sur la moyenne, avec une marge, et rien de variable dedans (pas d'allocation, pas de lecture de fichier, pas de chargement).
