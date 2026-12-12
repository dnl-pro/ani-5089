// Chapitre 13, exo 6 : les reglages qu'il faut proposer. Une application est-elle accessible,
// et que lui manque-t-il en premier ?
#include <iostream>
#include <string>

int main() {
	long long n = 0;
	if (!(std::cin >> n)) {
		n = 0;
	}
	long long accessibles = 0;
	for (long long i = 0; i < n; ++i) {
		std::string nom, deplacement, rotation;
		int vignettage = 0, avant = 0;
		if (!(std::cin >> nom >> deplacement >> rotation >> vignettage >> avant)) {
			break;
		}
		// Les controles dans l'ordre : on s'arrete au premier qui echoue.
		std::string verdict;
		if (deplacement == "CONTINU") {
			verdict = "PAS DE TELEPORTATION"; // la teleportation n'est pas proposee
		} else if (rotation == "CONTINUE") {
			verdict = "PAS DE CRANS"; // les crans ne sont pas proposes
		} else if (deplacement != "LES_DEUX" || rotation != "LES_DEUX") {
			verdict = "PAS DE CHOIX"; // le controle 3 porte sur les deux champs
		} else if (vignettage == 0) {
			verdict = "PAS DE VIGNETTAGE";
		} else if (avant == 0) {
			verdict = "REGLAGES CACHES";
		} else {
			verdict = "ACCESSIBLE";
			++accessibles;
		}
		std::cout << nom << ' ' << verdict << '\n';
	}
	std::cout << "ACCESSIBLES " << accessibles << '\n';
	return 0;
}
