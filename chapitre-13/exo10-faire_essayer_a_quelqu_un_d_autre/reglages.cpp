// =============================================================================
//  Chapitre 13, exo 10 : les quatre reglages proposes AVANT la premiere experience.
//
//  Ce programme fixe les reglages par defaut du chapitre (confort d'abord) et les
//  affiche sur une ligne, a recopier dans l'etiquette "Reglages choisis :" de chaque
//  fiche. Chaque reglage peut etre change au lancement par une variable
//  d'environnement, sans recompiler : la personne choisit AVANT d'essayer.
//
//      DEPLACEMENT   teleportation | continu       (defaut teleportation)
//      ROTATION      crans | continue              (defaut crans)
//      ANGLE_CRANS   angle d'un cran en degres     (defaut 30)
//      VIGNETTAGE    oui | non                     (defaut oui)
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <string>

struct Reglages {
	std::string deplacement;	// teleportation ou continu
	std::string rotation;		// crans ou continue
	int angleCrans;				// degres, utile seulement avec la rotation par crans
	bool vignettage;			// vignette qui se ferme pendant le mouvement continu
};

static std::string Variable(const char *nom, const char *defaut) {
	const char *t = std::getenv(nom);
	return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
}

static Reglages Proposer() {
	Reglages r;
	r.deplacement = Variable("DEPLACEMENT", "teleportation");
	r.rotation = Variable("ROTATION", "crans");
	r.angleCrans = std::atoi(Variable("ANGLE_CRANS", "30").c_str());
	if (r.angleCrans <= 0) r.angleCrans = 30;
	r.vignettage = (Variable("VIGNETTAGE", "oui") != "non");
	return r;
}

int main() {
	const Reglages r = Proposer();
	std::printf("deplacement : %s\n", r.deplacement.c_str());
	std::printf("rotation : %s\n", r.rotation.c_str());
	std::printf("angle des crans : %d degres\n", r.angleCrans);
	std::printf("vignettage : %s\n", r.vignettage ? "oui" : "non");
	std::printf("Reglages choisis : deplacement %s, rotation %s, crans %d degres, vignettage %s\n", r.deplacement.c_str(),
				r.rotation.c_str(), r.angleCrans, r.vignettage ? "oui" : "non");
	return 0;
}
