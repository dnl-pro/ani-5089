// Chapitre 12, exo 5 : la formule a deux nombres.
//
// Entree : "fixe pente budget" (microsecondes ; pente = microsecondes par
// million de pixels et par oeil), puis N, puis N lignes
// "nom largeur hauteur echelle" (taille recommandee par oeil, echelle en
// milliemes).
//
// Pour chaque cas :
//   largeur' = largeur * echelle / 1000 (division entiere), idem hauteur'
//   pixels   = largeur' * hauteur'
//   gpu      = fixe + pente * pixels / 1000000   (multiplier AVANT de diviser)
//   verdict  = TIENT si gpu <= budget, DEPASSE sinon
//   plus grande echelle qui tient : balayage de 200 a 2000 inclus, de 5 en 5,
//   avec les dimensions recommandees (largeur, hauteur) ; AUCUNE si meme 200
//   depasse.
// Sortie : "nom pixels gpu verdict echelleMax" par cas, puis TIENNENT n.
#include <iostream>
#include <string>

namespace {

long long Pixels(long long largeur, long long hauteur, long long echelle) {
	const long long l = largeur * echelle / 1000;
	const long long h = hauteur * echelle / 1000;
	return l * h;
}

long long TempsGpu(long long fixe, long long pente, long long pixels) {
	return fixe + pente * pixels / 1000000;
}

} // namespace

int main() {
	long long fixe = 0;
	long long pente = 0;
	long long budget = 0;
	long long n = 0;
	if (!(std::cin >> fixe >> pente >> budget)) {
		fixe = pente = budget = 0;
	}
	if (!(std::cin >> n) || n < 0) {
		n = 0;
	}

	long long tiennent = 0;

	for (long long i = 0; i < n; ++i) {
		std::string nom;
		long long largeur = 0;
		long long hauteur = 0;
		long long echelle = 0;
		if (!(std::cin >> nom >> largeur >> hauteur >> echelle)) {
			break;
		}

		const long long pixels = Pixels(largeur, hauteur, echelle);
		const long long gpu = TempsGpu(fixe, pente, pixels);
		const bool tient = (gpu <= budget);
		if (tient) {
			++tiennent;
		}

		// La plus grande echelle qui tient, parmi 200, 205, ..., 2000.
		long long meilleure = -1;
		for (long long e = 200; e <= 2000; e += 5) {
			if (TempsGpu(fixe, pente, Pixels(largeur, hauteur, e)) <= budget) {
				meilleure = e;
			}
		}

		std::cout << nom << ' ' << pixels << ' ' << gpu << ' ' << (tient ? "TIENT" : "DEPASSE")
				  << ' ';
		if (meilleure < 0) {
			std::cout << "AUCUNE";
		} else {
			std::cout << meilleure;
		}
		std::cout << '\n';
	}

	std::cout << "TIENNENT " << tiennent << '\n';
	return 0;
}
