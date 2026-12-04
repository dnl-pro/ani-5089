// Chapitre 12, exo 6 : les ordres, et le compteur reste a zero.
//
// Entree : N, puis N lignes "nom objets groupes elimines".
//
// Pour chaque salle :
//   restants       = max(0, objets - elimines)
//   sans instances = restants * 2                     (un ordre par objet et par oeil)
//   groupes utilises = min(groupes, restants)         (0 quand il ne reste rien)
//   avec instances = groupes utilises * 2             (un ordre par groupe et par oeil)
//   verdict : AABB ABSENTES si aucun objet n'a ete elimine (elimines == 0),
//             meme pour une salle vide ; sinon OK.
// Sortie : "nom restants sans avec verdict" par salle, puis
//   ECONOMISES n : somme des ordres epargnes par l'instanciation (sans - avec)
//   SUSPECTES n  : nombre de salles AABB ABSENTES
#include <algorithm>
#include <iostream>
#include <string>

int main() {
	long long n = 0;
	if (!(std::cin >> n) || n < 0) {
		n = 0;
	}

	long long economises = 0;
	long long suspectes = 0;

	for (long long i = 0; i < n; ++i) {
		std::string nom;
		long long objets = 0;
		long long groupes = 0;
		long long elimines = 0;
		if (!(std::cin >> nom >> objets >> groupes >> elimines)) {
			break;
		}

		const long long restants = std::max(0LL, objets - elimines);
		const long long sans = restants * 2;
		const long long utilises = std::min(groupes, restants);
		const long long avec = std::max(0LL, utilises) * 2;
		const bool absentes = (elimines == 0);

		economises += sans - avec;
		if (absentes) {
			++suspectes;
		}
		std::cout << nom << ' ' << restants << ' ' << sans << ' ' << avec << ' '
				  << (absentes ? "AABB ABSENTES" : "OK") << '\n';
	}

	std::cout << "ECONOMISES " << economises << '\n';
	std::cout << "SUSPECTES " << suspectes << '\n';
	return 0;
}
