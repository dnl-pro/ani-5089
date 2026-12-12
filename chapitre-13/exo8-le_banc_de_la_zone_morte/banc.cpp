// Chapitre 13, exo 8 : le banc de la zone morte.
// Zone morte de 0,15, vitesse maximale de 2,5 m/s, six valeurs de manche.
// Sortie : en colonnes, la valeur de manche, la vitesse seuillee, la vitesse retiree (m/s).
#include "manche.h"

#include <cstdio>

int main() {
	const double zone = 0.15;
	const double vitesseMax = 2.5;
	const double valeurs[6] = { 0.0, 0.08, 0.15, 0.30, 0.60, 1.00 };
	for (double manche : valeurs) {
		std::printf("%.2f %.3f %.3f\n", manche, VitesseSeuillee(manche, zone, vitesseMax),
					VitesseRetiree(manche, zone, vitesseMax));
	}
	return 0;
}
