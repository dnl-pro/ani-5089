// Chapitre 13, exo 1 : noter le risque d'une seance selon les mouvements qu'elle impose.
#include <iostream>
#include <string>

struct Risque {
	const char *niveau;
	long long poids;
};

// Les sept mouvements exacts ; tout autre nom est INCONNU, de poids 0.
static Risque Evaluer(const std::string &mouvement) {
	if (mouvement == "TOURNER_LA_TETE" || mouvement == "MARCHER") return { "NUL", 0 };
	if (mouvement == "VITESSE_CONSTANTE") return { "FAIBLE", 1 };
	if (mouvement == "ACCELERER" || mouvement == "MONTER_DESCENDRE") return { "FORT", 3 };
	if (mouvement == "TOURNER_A_LA_MANETTE" || mouvement == "DEPLACE_SANS_LE_VOULOIR") return { "TRES_FORT", 8 };
	return { "INCONNU", 0 };
}

int main() {
	long long n = 0;
	if (!(std::cin >> n)) {
		n = 0;
	}
	long long total = 0, tresForts = 0;
	for (long long i = 0; i < n; ++i) {
		std::string mouvement;
		long long secondes = 0;
		if (!(std::cin >> mouvement >> secondes)) {
			break;
		}
		const Risque r = Evaluer(mouvement);
		const long long score = secondes * r.poids; // la duree multipliee par le poids
		total += score;
		if (std::string(r.niveau) == "TRES_FORT") {
			++tresForts;
		}
		std::cout << mouvement << ' ' << r.niveau << ' ' << score << '\n';
	}
	// Les deux lignes de bilan s'affichent toujours, meme a zero.
	std::cout << "TOTAL " << total << '\n';
	std::cout << "TRES FORTS " << tresForts << '\n';
	return 0;
}
