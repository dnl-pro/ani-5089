// Chapitre 12, exo 4 : ce qu'une moyenne cache.
//
// Entree : "budget N" (microsecondes), puis N durees d'image, une par ligne.
//
// Sortie, cinq lignes dans cet ordre :
//   MOYENNE n       somme / N, division entiere
//   MEDIANE n       sur une COPIE triee ; N pair : (deux du milieu) / 2, entiere
//   MAXIMUM n       la plus grande duree
//   DEPASSEMENTS n  durees STRICTEMENT superieures au budget
//   PIRE SUITE n    plus longue serie de depassements consecutifs, dans l'ordre
//                   de lecture (pas dans l'ordre trie)
// S'il n'y a aucune duree, les cinq nombres valent zero.
#include <algorithm>
#include <iostream>
#include <vector>

int main() {
	long long budget = 0;
	long long n = 0;
	if (!(std::cin >> budget >> n) || n < 0) {
		n = 0;
	}

	std::vector<long long> durees;
	for (long long i = 0; i < n; ++i) {
		long long d = 0;
		if (!(std::cin >> d)) {
			break;
		}
		durees.push_back(d);
	}

	long long moyenne = 0;
	long long mediane = 0;
	long long maximum = 0;
	long long depassements = 0;
	long long pireSuite = 0;

	if (!durees.empty()) {
		const long long taille = (long long)durees.size();

		long long somme = 0;
		long long serie = 0;
		maximum = durees[0];
		for (long long d : durees) {
			somme += d;
			maximum = std::max(maximum, d);
			if (d > budget) {
				++depassements;
				++serie;
				pireSuite = std::max(pireSuite, serie);
			} else {
				serie = 0;
			}
		}
		moyenne = somme / taille;

		// La mediane se lit sur une copie triee ; l'ordre de lecture est garde
		// pour la serie, deja calculee ci-dessus.
		std::vector<long long> triees = durees;
		std::sort(triees.begin(), triees.end());
		if (taille % 2 == 1) {
			mediane = triees[taille / 2];
		} else {
			mediane = (triees[taille / 2 - 1] + triees[taille / 2]) / 2;
		}
	}

	std::cout << "MOYENNE " << moyenne << '\n';
	std::cout << "MEDIANE " << mediane << '\n';
	std::cout << "MAXIMUM " << maximum << '\n';
	std::cout << "DEPASSEMENTS " << depassements << '\n';
	std::cout << "PIRE SUITE " << pireSuite << '\n';
	return 0;
}
