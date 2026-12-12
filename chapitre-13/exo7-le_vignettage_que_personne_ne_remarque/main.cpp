// Chapitre 13, exo 7 : ouvrir et refermer le vignettage progressivement, image par image.
// Intensite en milliemes, durees en microsecondes.
#include <iostream>

int main() {
	long long maxi = 0, duree = 0, pas = 0, n = 0;
	if (!(std::cin >> maxi >> duree >> pas >> n)) {
		return 0;
	}
	// Pas d'intensite : maxi * pas / duree, en division entiere, au moins 1 des que maxi est non nul.
	long long increment = 0;
	if (duree > 0) {
		increment = maxi * pas / duree;
	} else {
		increment = maxi; // duree nulle : fermeture instantanee (evite la division par zero)
	}
	if (maxi != 0 && increment < 1) {
		increment = 1;
	}
	long long intensite = 0, premierePleine = 0, pleines = 0;
	for (long long i = 1; i <= n; ++i) {
		long long bouge = 0;
		if (!(std::cin >> bouge)) {
			break;
		}
		if (bouge != 0) {
			intensite += increment; // monte, sans depasser maxi
			if (intensite > maxi) {
				intensite = maxi;
			}
		} else {
			intensite -= increment; // descend du meme pas, sans passer sous zero
			if (intensite < 0) {
				intensite = 0;
			}
		}
		if (intensite == maxi) {
			if (premierePleine == 0) {
				premierePleine = i;
			}
			++pleines;
		}
		std::cout << i << ' ' << intensite << '\n'; // l'intensite apres la mise a jour
	}
	std::cout << "PLEIN " << premierePleine << '\n';
	std::cout << "PLEINES " << pleines << '\n';
	return 0;
}
