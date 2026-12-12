// Chapitre 13, exo 5 : la rotation par crans et son armement.
// Angles en degres entiers, axe du manche en milliemes (peut etre negatif).
#include <iostream>

int main() {
	long long cran = 0, seuil = 0, n = 0;
	if (!(std::cin >> cran >> seuil >> n)) {
		return 0;
	}
	bool arme = true; // au depart, le mecanisme est arme
	long long cumul = 0, crans = 0, sansArmement = 0;
	for (long long i = 1; i <= n; ++i) {
		long long axe = 0;
		if (!(std::cin >> axe)) {
			break;
		}
		const long long absolu = (axe < 0) ? -axe : axe;
		long long pivot = 0;
		if (absolu < seuil) {
			arme = true; // sous le seuil : on rearme
		} else {
			++sansArmement; // ce qu'aurait donne un programme qui teste le niveau
			if (arme) {
				pivot = (axe < 0) ? -cran : cran; // le pivot prend le signe de l'axe
				arme = false;
			}
		}
		if (pivot != 0) {
			++crans;
		}
		cumul += pivot;
		std::cout << i << ' ' << axe << ' ' << pivot << ' ' << cumul << '\n';
	}
	std::cout << "CRANS " << crans << '\n';
	std::cout << "SANS ARMEMENT " << sansArmement << '\n';
	return 0;
}
