// Chapitre 13, exo 3 : aplatir, renormaliser et se garder du regard vertical.
// Toutes les composantes sont en milliemes, entieres, et peuvent etre negatives.
#include <cmath>
#include <iostream>
#include <string>

// Racine entiere : le plus grand entier r dont le carre ne depasse pas v (sans virgule dans le resultat).
static long long RacineEntiere(long long v) {
	if (v <= 0) {
		return 0;
	}
	long long r = (long long)std::sqrt((double)v);
	while (r * r > v) {
		--r;
	}
	while ((r + 1) * (r + 1) <= v) {
		++r;
	}
	return r;
}

int main() {
	long long n = 0;
	if (!(std::cin >> n)) {
		n = 0;
	}
	long long verticaux = 0, utilisables = 0;
	for (long long i = 0; i < n; ++i) {
		std::string nom;
		long long x = 0, y = 0, z = 0;
		if (!(std::cin >> nom >> x >> y >> z)) {
			break;
		}
		(void)y; // l'aplatissement met la composante verticale a zero : y ne sert plus
		const long long longueur = RacineEntiere(x * x + z * z); // longueur au sol
		if (longueur <= 100) { // garde-fou, avant toute division
			++verticaux;
			std::cout << nom << " REGARD VERTICAL\n";
			continue;
		}
		++utilisables;
		const long long ax = x * 1000 / longueur; // la division entiere tronque vers zero, meme pour les negatifs
		const long long az = z * 1000 / longueur;
		const long long dx = -az; // la droite : un quart de tour dans le plan horizontal
		const long long dz = ax;
		std::cout << nom << ' ' << ax << ' ' << az << ' ' << dx << ' ' << dz << '\n';
	}
	std::cout << "VERTICAUX " << verticaux << '\n';
	std::cout << "UTILISABLES " << utilisables << '\n';
	return 0;
}
