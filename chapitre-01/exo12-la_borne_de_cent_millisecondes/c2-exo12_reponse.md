# Exo 12 : la borne de cent millisecondes

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

## Le modèle

La tête tourne en lacet : `angle(t) = A·sin(2π·f·t)` avec f = 1 Hz et A = 12,73° pour que la **vitesse de pointe soit de 80°/s** (valeur réaliste). On mesure la vitesse à un instant t0, puis on extrapole à vitesse constante de dt (de 10 ms à 1 s). La **vraie pose** est obtenue en simulant le mouvement par pas de 1 ms. L'erreur est l'écart d'angle entre la pose extrapolée et la vraie. On balaye 360 instants t0 sur une période et on garde la **pire** erreur et la moyenne. Hypothèse à noter : le mouvement de tête est une oscillation de 1 Hz, pas une mesure sur de vraies têtes.

## Code

```cpp
// exo12 : la borne de cent millisecondes.
// La tete tourne en lacet : angle(t) = A sin(2 pi f t), avec f = 1 Hz et A choisi pour que la vitesse
// de pointe soit 80 degres/seconde (A = 80 / (2 pi f) = 12,73 degres). On "mesure" la vitesse a un
// instant t0 puis on extrapole a vitesse constante de dt (10 ms a 1 s) ; la vraie pose est obtenue
// en simulant le mouvement par pas de 1 ms. L'erreur est l'angle entre la pose extrapolee et la
// vraie. On balaye 360 instants t0 sur une periode et on garde le pire (et la moyenne).
#include <algorithm>
#include <cmath>
#include <cstdio>
static const double pi = 3.14159265358979323846;
int main() {
	const double f = 1.0, vitessePointe = 80.0 * pi / 180.0; // rad/s
	const double A = vitessePointe / (2 * pi * f);			  // amplitude en rad
	auto angle = [&](double t) { return A * std::sin(2 * pi * f * t); };
	auto vitesse = [&](double t) { return A * 2 * pi * f * std::cos(2 * pi * f * t); };
	const double durees[] = { 0.010, 0.020, 0.050, 0.100, 0.200, 0.500, 1.000 };
	std::printf("duree_ms pire_erreur_deg erreur_moyenne_deg\n");
	for (double dt : durees) {
		double pire = 0, somme = 0;
		const int n = 360;
		for (int i = 0; i < n; ++i) {
			const double t0 = (double)i / n / f;
			// vraie pose : on simule le mouvement par pas de 1 ms (la vitesse change a chaque pas)
			double vrai = angle(t0);
			const int pas = (int)std::lround(dt / 0.001);
			for (int k = 0; k < pas; ++k) vrai += 0.5 * (vitesse(t0 + k * 0.001) + vitesse(t0 + (k + 1) * 0.001)) * 0.001;
			const double extrapole = angle(t0) + vitesse(t0) * dt; // vitesse constante
			const double err = std::fabs(vrai - extrapole) * 180.0 / pi;
			pire = std::max(pire, err);
			somme += err;
		}
		std::printf("%.0f %.4f %.4f\n", dt * 1000.0, pire, somme / n);
	}
	return 0;
}
```

## Résultat

```
duree_ms pire_erreur_deg erreur_moyenne_deg
10 0.0251 0.0160
20 0.1005 0.0640
50 0.6266 0.3989
100 2.4858 1.5825
200 9.6198 6.1241
500 47.4162 30.1875
1000 80.0000 50.9283
```

## La courbe de l'erreur (pire cas, un # ≈ 2°)

```
   10 ms | # 0.0251°
   20 ms | # 0.1005°
   50 ms | # 0.6266°
  100 ms | # 2.4858°
  200 ms | ##### 9.6198°
  500 ms | ######################## 47.4162°
 1000 ms | ######################################## 80.0000°
```

## Où la borne de 100 ms se justifie

L'erreur croît comme le **carré** de la durée : elle est multipliée par 4 quand la durée double (0,63° à 50 ms, 2,5° à 100 ms, 9,6° à 200 ms, 47° à 500 ms). Cent millisecondes est le dernier palier où le pire cas reste de l'ordre de quelques degrés (2,5°, moyenne 1,6°) : au-delà, l'extrapolation à vitesse constante devient fausse très vite (près de 10° à 200 ms) et la pose prédite n'est plus fiable. Le seuil « quelques degrés » est ici un choix de lecture, pas un seuil de perception mesuré : ce que la courbe montre avec certitude, c'est la croissance en carré et le fait que 100 ms est au bord de la zone où l'erreur reste petite.
