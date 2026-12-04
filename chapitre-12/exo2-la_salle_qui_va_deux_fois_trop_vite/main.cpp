// Chapitre 12, exo 2 : la salle qui va deux fois trop vite.
//
// Entree : N, puis N lignes "nom pas vitesse trames yeux".
//   pas     : pas de temps en microsecondes
//   vitesse : en milliemes d'unite par seconde
//   positions : en milliemes d'unite
//
// Sortie : une ligne "nom juste fautive remede" par cas, puis DERIVES n et
// LENTS n.
//   juste   = vitesse * pas * trames / 1000000
//   fautive = vitesse * pas * trames * yeux / 1000000   (boucle autour de tout)
//   remede  = vitesse * (pas / 2) * trames / 1000000    (pas divise par deux
//             AVANT de multiplier, meme quand le cas est deja en mono)
// On multiplie toujours avant de diviser (division entiere a la fin).
//   DERIVES : cas dont la position fautive differe de la juste.
//   LENTS   : cas dont la position du remede est inferieure a la juste.
#include <iostream>
#include <string>

namespace {

// Produit calcule sur 128 bits pour ne pas deborder, puis division entiere.
long long Position(long long vitesse, long long pas, long long trames, long long facteur) {
	const __int128 produit = (__int128)vitesse * pas * trames * facteur;
	return (long long)(produit / 1000000);
}

} // namespace

int main() {
	long long n = 0;
	if (!(std::cin >> n) || n < 0) {
		n = 0;
	}

	long long derives = 0;
	long long lents = 0;

	for (long long i = 0; i < n; ++i) {
		std::string nom;
		long long pas = 0;
		long long vitesse = 0;
		long long trames = 0;
		long long yeux = 0;
		if (!(std::cin >> nom >> pas >> vitesse >> trames >> yeux)) {
			break;
		}

		const long long juste = Position(vitesse, pas, trames, 1);
		const long long fautive = Position(vitesse, pas, trames, yeux);
		const long long remede = Position(vitesse, pas / 2, trames, 1);

		if (fautive != juste) {
			++derives;
		}
		if (remede < juste) {
			++lents;
		}
		std::cout << nom << ' ' << juste << ' ' << fautive << ' ' << remede << '\n';
	}

	std::cout << "DERIVES " << derives << '\n';
	std::cout << "LENTS " << lents << '\n';
	return 0;
}
