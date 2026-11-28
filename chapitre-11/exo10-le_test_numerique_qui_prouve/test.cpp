// =============================================================================
//  Exo 10 : le test numerique qui prouve.
//
//  Un test SANS TETE : il ne cree ni fenetre, ni peripherique graphique, ni
//  rendu. Il cree une session, pose une pose scriptee, avance de dix trames
//  (0 a 9) et releve cinq valeurs entieres a chaque trame :
//      instant : l'instant predit d'affichage, en microsecondes ;
//      image   : l'index de l'image dans l'anneau (trois images) ;
//      x, y    : deux composantes de la pose de l'oeil gauche, en millimetres
//                (c'est-a-dire en milliemes de metre).
//
//  La pose scriptee, la meme pour les deux configurations :
//      - soixante-douze trames par seconde : instant = trame / 72 s ;
//      - la tete tourne de 1.5 degre par trame (lacet) ;
//      - la hauteur de la tete ondule : 1.700 m + 0.012 m * sin(pi * trame / 3) ;
//      - l'oeil gauche est a 31.4 mm a gauche du centre de la tete, dans le
//        repere de la tete : x_monde = -0.0314 * cos(lacet).
//
//  Les deux configurations sont le MEME code, instancie avec deux precisions :
//      sim   : calcul en double precision ;
//      autre : calcul en simple precision (float), comme on le fait en general
//              sur un GPU.
//  Ce n'est pas un autre backend graphique : il n'y en a pas ici de disponible
//  sans fenetre, et pas de casque. Voir reponse.txt.
//
//  Usage :
//      test sim <fichier>                    ecrit les dix lignes de la config sim
//      test autre <fichier>                  ecrit les dix lignes de l'autre config
//      test comparer <a> <b> <sortie>        ecrit l'ecart ligne a ligne
//  Chaque commande est une execution separee du programme.
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

	const int kTrames = 10;
	const int kImagesDeLAnneau = 3;
	const int kTramesParSeconde = 72;

	struct Releve {
		long long trame = 0;
		long long instant = 0;
		long long image = 0;
		long long x = 0;
		long long y = 0;
	};

	// La session sans tete : aucune fenetre, aucun peripherique.
	template <typename Reel>
	class SessionSansTete {
	public:
		// Releve les cinq valeurs a la trame donnee, sur la pose scriptee.
		Releve Mesurer(int trame) const {
			const Reel pi = static_cast<Reel>(3.14159265358979323846);
			Releve r;
			r.trame = trame;

			// instant predit, en microsecondes, tronque
			const Reel secondes = static_cast<Reel>(trame) / static_cast<Reel>(kTramesParSeconde);
			r.instant = static_cast<long long>(std::floor(secondes * static_cast<Reel>(1000000)));

			// index d'image dans l'anneau
			r.image = trame % kImagesDeLAnneau;

			// pose de l'oeil gauche
			const Reel lacet = static_cast<Reel>(1.5) * static_cast<Reel>(trame) * pi / static_cast<Reel>(180);
			const Reel hauteur =
				static_cast<Reel>(1.7) + static_cast<Reel>(0.012) * std::sin(pi * static_cast<Reel>(trame) / static_cast<Reel>(3));
			const Reel xMonde = static_cast<Reel>(-0.0314) * std::cos(lacet);

			// en millimetres, arrondi au plus proche
			r.x = std::llround(xMonde * static_cast<Reel>(1000));
			r.y = std::llround(hauteur * static_cast<Reel>(1000));
			return r;
		}
	};

	template <typename Reel>
	bool Ecrire(const std::string &chemin) {
		SessionSansTete<Reel> session;
		std::ofstream f(chemin, std::ios::binary);
		if (!f) return false;
		for (int t = 0; t < kTrames; ++t) {
			const Releve r = session.Mesurer(t);
			f << "trame : " << r.trame << ", instant : " << r.instant << ", image : " << r.image
			  << ", x : " << r.x << ", y : " << r.y << '\n';
		}
		return static_cast<bool>(f);
	}

	bool Lire(const std::string &chemin, std::vector<Releve> &releves) {
		std::ifstream f(chemin);
		if (!f) return false;
		std::string ligne;
		while (std::getline(f, ligne)) {
			if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
			if (ligne.empty()) continue;
			Releve r;
			if (std::sscanf(ligne.c_str(),
							"trame : %lld, instant : %lld, image : %lld, x : %lld, y : %lld",
							&r.trame, &r.instant, &r.image, &r.x, &r.y) != 5) {
				return false;
			}
			releves.push_back(r);
		}
		return true;
	}

	long long Absolu(long long v) { return v < 0 ? -v : v; }

	bool Comparer(const std::string &a, const std::string &b, const std::string &sortie) {
		std::vector<Releve> ra, rb;
		if (!Lire(a, ra) || !Lire(b, rb)) {
			std::fprintf(stderr, "lecture impossible ou format invalide\n");
			return false;
		}
		if (ra.size() != rb.size() || ra.empty()) {
			std::fprintf(stderr, "les deux releves n'ont pas le meme nombre de trames\n");
			return false;
		}
		std::ofstream f(sortie, std::ios::binary);
		if (!f) return false;
		long long ecartTotal = 0;
		for (std::size_t i = 0; i < ra.size(); ++i) {
			if (ra[i].trame != rb[i].trame) {
				std::fprintf(stderr, "les trames ne correspondent pas a la ligne %zu\n", i + 1);
				return false;
			}
			const long long ei = Absolu(ra[i].instant - rb[i].instant);
			const long long eg = Absolu(ra[i].image - rb[i].image);
			const long long ex = Absolu(ra[i].x - rb[i].x);
			const long long ey = Absolu(ra[i].y - rb[i].y);
			ecartTotal += ei + eg + ex + ey;
			f << "trame : " << ra[i].trame << ", ecart instant : " << ei << ", ecart image : " << eg
			  << ", ecart x : " << ex << ", ecart y : " << ey << '\n';
		}
		std::printf("%zu trames comparees, ecart total : %lld\n", ra.size(), ecartTotal);
		return static_cast<bool>(f);
	}

} // namespace

int main(int argc, char **argv) {
	if (argc == 3 && std::strcmp(argv[1], "sim") == 0) {
		return Ecrire<double>(argv[2]) ? 0 : 1;
	}
	if (argc == 3 && std::strcmp(argv[1], "autre") == 0) {
		return Ecrire<float>(argv[2]) ? 0 : 1;
	}
	if (argc == 5 && std::strcmp(argv[1], "comparer") == 0) {
		return Comparer(argv[2], argv[3], argv[4]) ? 0 : 1;
	}
	std::fprintf(stderr,
				 "usage : test sim <fichier> | test autre <fichier> | test comparer <a> <b> <sortie>\n");
	return 2;
}
