// Chapitre 12, exo 1 : ce qui double et ce qui ne devrait pas.
//
// Entree : N, puis N lignes "nom cout depend" (depend = 1 si le poste depend du
// point de vue, 0 sinon). Tous les temps sont des entiers en microsecondes.
//
// Sortie : une ligne "nom cout" par poste (le cout d'une trame stereo BIEN
// ecrite : double si le poste depend du point de vue, simple sinon), puis les
// quatre lignes de bilan, toujours affichees, meme sans poste :
//   MONO     somme de tous les couts, sans doublement
//   STEREO   somme des couts affiches ligne par ligne
//   FAUTIF   le double de MONO (boucle ecrite autour de tout)
//   GASPILLE FAUTIF moins STEREO
#include <iostream>
#include <string>

int main() {
	long long n = 0;
	if (!(std::cin >> n) || n < 0) {
		n = 0;
	}

	long long mono = 0;
	long long stereo = 0;

	for (long long i = 0; i < n; ++i) {
		std::string nom;
		long long cout = 0;
		int depend = 0;
		if (!(std::cin >> nom >> cout >> depend)) {
			break;
		}
		const long long bienEcrit = (depend == 1) ? 2 * cout : cout;
		mono += cout;
		stereo += bienEcrit;
		std::cout << nom << ' ' << bienEcrit << '\n';
	}

	const long long fautif = 2 * mono;
	std::cout << "MONO " << mono << '\n';
	std::cout << "STEREO " << stereo << '\n';
	std::cout << "FAUTIF " << fautif << '\n';
	std::cout << "GASPILLE " << (fautif - stereo) << '\n';
	return 0;
}
