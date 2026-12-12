// Chapitre 13, exo 8 : les deux traitements de la zone morte du manche.
// Le manche va de -1 a +1 (1 = a fond), la zone morte est comparee a la valeur ABSOLUE du manche :
// un manche tire en arriere a la meme zone morte.
#ifndef MANCHE_H
#define MANCHE_H

// Premiere version : on SEUILLE. Sous la zone morte, rien ; au-dessus, on ignore simplement
// la zone sans rien retirer, donc la vitesse saute d'un coup au franchissement du seuil.
inline double VitesseSeuillee(double manche, double zone, double vitesseMax) {
	const double absolue = (manche < 0.0) ? -manche : manche;
	if (absolue < zone) {
		return 0.0;
	}
	return vitesseMax * manche; // le signe du manche est conserve
}

// Deuxieme version : on RETIRE la zone morte et on remet le reste a l'echelle.
// La vitesse repart de zero au seuil et rejoint quand meme la vitesse maximale a fond.
inline double VitesseRetiree(double manche, double zone, double vitesseMax) {
	const double absolue = (manche < 0.0) ? -manche : manche;
	if (absolue < zone) {
		return 0.0;
	}
	const double signe = (manche < 0.0) ? -1.0 : 1.0;
	return signe * vitesseMax * (absolue - zone) / (1.0 - zone);
}

#endif
