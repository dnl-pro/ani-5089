// Chapitre 12, exo 7 : six fois un ecran de bureau.
//
// Entree : "refLargeur refHauteur refYeux refHertz" (l'affichage de reference),
// puis N, puis N lignes "nom largeur hauteur yeux hertz".
//
// Pour chaque affichage :
//   debit   = largeur * hauteur * yeux * hertz           (pixels par seconde)
//   rapport = debit * 100 / debitReference               (centiemes, division
//             entiere, les quatre facteurs multiplies AVANT de diviser) ;
//             0 si le debit de reference vaut zero.
// Sortie : "nom debit rapport" par affichage, puis
//   REFERENCE n   : le debit de la reference
//   PLUS LOURDS n : affichages dont le rapport est >= 200
// Les calculs se font sur 128 bits : le produit depasse vite le milliard.
#include <iostream>
#include <string>

namespace {

using Grand = __int128;

std::string Texte(Grand v) {
	if (v == 0) {
		return "0";
	}
	const bool negatif = (v < 0);
	if (negatif) {
		v = -v;
	}
	std::string s;
	while (v > 0) {
		s.insert(s.begin(), (char)('0' + (int)(v % 10)));
		v /= 10;
	}
	if (negatif) {
		s.insert(s.begin(), '-');
	}
	return s;
}

} // namespace

int main() {
	long long refLargeur = 0;
	long long refHauteur = 0;
	long long refYeux = 0;
	long long refHertz = 0;
	long long n = 0;
	if (!(std::cin >> refLargeur >> refHauteur >> refYeux >> refHertz)) {
		refLargeur = refHauteur = refYeux = refHertz = 0;
	}
	if (!(std::cin >> n) || n < 0) {
		n = 0;
	}

	const Grand reference = (Grand)refLargeur * refHauteur * refYeux * refHertz;
	long long plusLourds = 0;

	for (long long i = 0; i < n; ++i) {
		std::string nom;
		long long largeur = 0;
		long long hauteur = 0;
		long long yeux = 0;
		long long hertz = 0;
		if (!(std::cin >> nom >> largeur >> hauteur >> yeux >> hertz)) {
			break;
		}

		const Grand debit = (Grand)largeur * hauteur * yeux * hertz;
		const Grand rapport = (reference == 0) ? 0 : debit * 100 / reference;
		if (rapport >= 200) {
			++plusLourds;
		}
		std::cout << nom << ' ' << Texte(debit) << ' ' << Texte(rapport) << '\n';
	}

	std::cout << "REFERENCE " << Texte(reference) << '\n';
	std::cout << "PLUS LOURDS " << plusLourds << '\n';
	return 0;
}
