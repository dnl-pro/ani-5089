// Chapitre 13, exo 2 : retirer la zone morte du manche, et non la seuiller.
// Tout est en milliemes : manche 1000 = a fond, vitesse maximale 2,5 m/s = 2500.
#include <iostream>

int main() {
	long long zone = 0, maximum = 0, n = 0;
	if (!(std::cin >> zone >> maximum >> n)) {
		return 0;
	}
	long long morts = 0, ecart = 0;
	for (long long i = 0; i < n; ++i) {
		long long manche = 0;
		if (!(std::cin >> manche)) {
			break;
		}
		const long long signe = (manche < 0) ? -1 : 1;
		const long long absolue = (manche < 0) ? -manche : manche;
		long long seuillee = 0, retiree = 0;
		if (absolue < zone) {
			++morts; // dans la zone morte : les deux vitesses valent 0
		} else {
			seuillee = maximum * absolue / 1000; // on ignore la zone sans rien retirer
			if (zone >= 1000) {
				retiree = maximum; // zone de 1000 : le manche atteint la zone, donc le maximum
			} else {
				retiree = maximum * (absolue - zone) / (1000 - zone); // on retire la zone, puis on remet a l'echelle
			}
		}
		seuillee *= signe; // les deux vitesses gardent le signe du manche
		retiree *= signe;
		const long long diff = seuillee - retiree;
		ecart += (diff < 0) ? -diff : diff;
		std::cout << seuillee << ' ' << retiree << '\n';
	}
	std::cout << "MORTS " << morts << '\n';
	std::cout << "ECART " << ecart << '\n';
	return 0;
}
