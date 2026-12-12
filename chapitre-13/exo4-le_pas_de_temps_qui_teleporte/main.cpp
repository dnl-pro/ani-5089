// Chapitre 13, exo 4 : borner le pas de temps avant de le multiplier par la vitesse.
// Durees en microsecondes, vitesse en milliemes de m/s, distances en milliemes de m.
#include <iostream>

int main() {
	const long long borne = 250000; // un quart de seconde
	long long vitesse = 0, defaut = 0, n = 0;
	if (!(std::cin >> vitesse >> defaut >> n)) {
		return 0;
	}
	long long bornes = 0, total = 0;
	for (long long i = 0; i < n; ++i) {
		long long pas = 0;
		if (!(std::cin >> pas)) {
			break;
		}
		bool refuse = false;
		if (pas < 0 || pas > borne) { // comparaisons strictes : zero et 250000 sont acceptes
			pas = defaut;			  // le pas de remplacement n'est pas verifie
			refuse = true;
			++bornes;
		}
		const long long distance = vitesse * pas / 1000000; // multiplier avant de diviser
		total += distance;
		std::cout << pas << ' ' << distance << ' ' << (refuse ? "BORNE" : "OK") << '\n';
	}
	std::cout << "BORNES " << bornes << '\n';
	std::cout << "TOTAL " << total << '\n';
	return 0;
}
