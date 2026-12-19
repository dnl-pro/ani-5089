// =============================================================================
//  Chapitre 14, exo 8 : un panneau qu'on lit vraiment.
//
//  Un panneau de texte ANCRE AU MONDE (il est accroche au mur du fond de la salle),
//  vu par l'oeil GAUCHE seul a la distance DISTANCE (en millimetres). Le texte est
//  dessine avec de petits cubes (une police de 5 x 7 cases) : chaque case a une
//  taille REELLE, donc la hauteur de lettre en millimetres est une vraie grandeur
//  du monde, la meme a toutes les distances.
//
//  La hauteur de lettre vient de la regle du chapitre :
//      hauteur de lettre = distance de reference / 57        (division entiere, mm)
//  La distance de reference est celle ou le panneau doit se lire sans effort
//  (REFERENCE, 1500 mm par defaut : le bon defaut du chapitre). Elle est calculee ici,
//  une seule fois, puis GARDEE pour les trois captures : seule la camera recule.
//
//  Variables d'environnement (developpement seulement) :
//      DISTANCE    distance de l'oeil au panneau, en mm (750 par defaut)
//      REFERENCE   distance pour laquelle la hauteur de lettre est calculee (1500)
//      IMAGES      nombre d'images (defaut 30)
//      IMAGE_OUT   chemin complet du PNG ecrit a la derniere image
// =============================================================================
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "Panneau"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

	// Le panneau : au plus cent caracteres (un panneau de casque en affiche cent).
	const char *kTexte = "POSTE 12 EN PANNE : ECRAN NOIR";
	const int kCaracteresMax = 100;

	// Police 5 colonnes x 7 lignes : '1' = case allumee. Seuls les caracteres du texte.
	const char *Glyphe(char c, int ligne) {
		static const char *A[7] = { "01110", "10001", "10001", "11111", "10001", "10001", "10001" };
		static const char *C[7] = { "01110", "10001", "10000", "10000", "10000", "10001", "01110" };
		static const char *E[7] = { "11111", "10000", "10000", "11110", "10000", "10000", "11111" };
		static const char *I[7] = { "01110", "00100", "00100", "00100", "00100", "00100", "01110" };
		static const char *N[7] = { "10001", "11001", "10101", "10011", "10001", "10001", "10001" };
		static const char *O[7] = { "01110", "10001", "10001", "10001", "10001", "10001", "01110" };
		static const char *P[7] = { "11110", "10001", "10001", "11110", "10000", "10000", "10000" };
		static const char *R[7] = { "11110", "10001", "10001", "11110", "10100", "10010", "10001" };
		static const char *S[7] = { "01111", "10000", "10000", "01110", "00001", "00001", "11110" };
		static const char *T[7] = { "11111", "00100", "00100", "00100", "00100", "00100", "00100" };
		static const char *U1[7] = { "00100", "01100", "00100", "00100", "00100", "00100", "01110" };
		static const char *U2[7] = { "01110", "10001", "00001", "00010", "00100", "01000", "11111" };
		static const char *DP[7] = { "00000", "00100", "00000", "00000", "00000", "00100", "00000" };
		static const char *VIDE[7] = { "00000", "00000", "00000", "00000", "00000", "00000", "00000" };
		switch (c) {
		case 'A': return A[ligne];
		case 'C': return C[ligne];
		case 'E': return E[ligne];
		case 'I': return I[ligne];
		case 'N': return N[ligne];
		case 'O': return O[ligne];
		case 'P': return P[ligne];
		case 'R': return R[ligne];
		case 'S': return S[ligne];
		case 'T': return T[ligne];
		case '1': return U1[ligne];
		case '2': return U2[ligne];
		case ':': return DP[ligne];
		default: return VIDE[ligne];
		}
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const long long distanceMm = std::atoll(Variable("DISTANCE", "750").c_str());
	const long long referenceMm = std::atoll(Variable("REFERENCE", "1500").c_str());
	const int nbImages = std::max(1, std::atoi(Variable("IMAGES", "30").c_str()));
	const std::string chemin = Variable("IMAGE_OUT", "panneau.png");

	if (distanceMm < 300 || distanceMm > 3500 || referenceMm < 300) {
		std::fprintf(stderr, "DISTANCE entre 300 et 3500 mm, REFERENCE d'au moins 300 mm\n");
		return 1;
	}
	const int nbCaracteres = (int)std::strlen(kTexte);
	if (nbCaracteres > kCaracteresMax) {
		std::fprintf(stderr, "le panneau a %d caracteres : au plus %d\n", nbCaracteres, kCaracteresMax);
		return 1;
	}

	// >>> LA HAUTEUR DE LETTRE : la regle du chapitre, distance / 57, calculee une fois.
	const long long hauteurLettreMm = referenceMm / 57;
	// <<< Elle reste la meme pour les trois captures : seule DISTANCE change.

	// Ce que l'oeil en fait : l'angle occupe (centiemes de degre) et les pixels, pour
	// une densite de 21 pixels par degre (Quest 2 : 2080 pixels pour 97 degres).
	const long long angle = hauteurLettreMm * 5700 / distanceMm;
	const long long pixels = 21 * angle / 100;
	std::printf("panneau : %d caracteres, hauteur de lettre %lld mm (reference %lld mm)\n", nbCaracteres,
				hauteurLettreMm, referenceMm);
	std::printf("distance %lld mm : angle %lld centiemes de degre, environ %lld pixels de hauteur\n",
				distanceMm, angle, pixels);

	const long long kLargeurOeil = 2080; // un oeil de Quest 2
	const long long kHauteurOeil = 2096;

	NkWindowConfig cfg;
	cfg.title = "Panneau";
	cfg.width = 1280;
	cfg.height = 720;
	cfg.centered = true;
	cfg.vsync = false;

	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		std::fprintf(stderr, "la fenetre n'a pas pu s'ouvrir\n");
		return 1;
	}

	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;

	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		std::fprintf(stderr, "aucune API graphique disponible\n");
		return 1;
	}

	NkRendererConfig cfgEcran = NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
	NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
	if (rEcran == nullptr || !rEcran->Initialize()) {
		std::fprintf(stderr, "le renderer d'ecran n'a pas pu s'initialiser\n");
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	NkOffscreenDesc od;
	od.width = (unsigned)kLargeurOeil;
	od.height = (unsigned)kHauteurOeil;
	od.hasDepth = true;
	od.hdr = false;
	od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
	od.readable = true;
	od.readback = true;
	od.name = "PanneauCible";

	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		std::fprintf(stderr, "cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	NkRendererConfig cfgScene = NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
	cfgScene.Enable(NK_SS_RENDER3D);
	cfgScene.Disable(NK_SS_SHADOW);
	cfgScene.Disable(NK_SS_RENDER2D);
	cfgScene.Disable(NK_SS_TEXT);
	cfgScene.Disable(NK_SS_OVERLAY);
	cfgScene.Enable(NK_SS_OFFSCREEN);

	NkRenderer *renderer = NkRenderer::Create(device, cfgScene);
	if (renderer == nullptr || !renderer->Initialize()) {
		std::fprintf(stderr, "le renderer de la scene n'a pas pu s'initialiser\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}
	renderer->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
	renderer->SetRenderSizeOverride((unsigned)kLargeurOeil, (unsigned)kHauteurOeil);

	// Le monde, en metres. Le mur du fond est en z = -2 ; l'oeil gauche est a la
	// distance demandee devant le panneau, a 1,50 m du sol, decale de la moitie
	// de l'ecart interpupillaire (64 mm) vers la gauche.
	const float32 murZ = -1.95f;
	const float32 hauteurOeil = 1.50f;
	const float32 ecartOeil = 0.064f;
	const float32 distance = (float32)distanceMm / 1000.f;
	const float32 caseM = (float32)hauteurLettreMm / 7.f / 1000.f; // une case, en metres

	int image = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen() && image < nbImages) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) {
				tourne = false;
			}
		}
		if (!tourne) break;
		++image;

		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();

			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();

			const float32 oeilX = -ecartOeil * 0.5f;
			NkCamera3DData cd;
			cd.position = { oeilX, hauteurOeil, murZ + distance };
			cd.target = { oeilX, hauteurOeil, murZ };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 100.f; // 2096 pixels sur 100 degres : environ 21 pixels par degre
			cd.aspect = (float32)kLargeurOeil / (float32)kHauteurOeil;
			cd.nearPlane = 0.05f;
			cd.farPlane = 200.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)image / 60.f;
			r3d->SetIBLStrength(0.6f);

			// Une lumiere qui eclaire le mur du fond depuis la salle.
			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { 0.f, -0.2f, -1.f };
			soleil.color = { 1.f, 1.f, 1.f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);

			auto cube = [&](NkVec3f centre, NkVec3f taille, NkVec3f couleur) {
				NkDrawCall3D dc;
				dc.mesh = renderer->GetMeshSystem()->GetCube();
				dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
				dc.aabb = { { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f,
							  centre.z - taille.z * 0.5f },
							{ centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f,
							  centre.z + taille.z * 0.5f } };
				dc.tint = couleur;
				dc.metallic = 0.f;
				dc.roughness = 0.9f;
				r3d->Submit(dc);
			};

			// Le mur du fond (gris clair), pose en z = murZ.
			cube({ 0.f, 1.25f, murZ - 0.05f }, { 4.f, 2.5f, 0.1f }, { 0.75f, 0.75f, 0.72f });

			// Le panneau : une plaque sombre un peu plus grande que le texte, puis les
			// lettres en cubes clairs posees devant. Largeur : 6 cases par caractere.
			const float32 largeurTexte = (float32)(nbCaracteres * 6 - 1) * caseM;
			const float32 marge = 2.f * caseM;
			const float32 plaqueL = largeurTexte + 2.f * marge;
			const float32 plaqueH = 7.f * caseM + 2.f * marge;
			const float32 epPlaque = 0.01f;
			cube({ 0.f, hauteurOeil, murZ + epPlaque * 0.5f }, { plaqueL, plaqueH, epPlaque },
				 { 0.05f, 0.06f, 0.09f });

			const float32 epLettre = 0.004f;
			const float32 x0 = -largeurTexte * 0.5f + caseM * 0.5f;
			const float32 yHaut = hauteurOeil + 3.f * caseM; // centre de la ligne du haut
			for (int k = 0; k < nbCaracteres; ++k) {
				for (int l = 0; l < 7; ++l) {
					const char *rangee = Glyphe(kTexte[k], l);
					for (int c = 0; c < 5; ++c) {
						if (rangee[c] != '1') continue;
						const float32 cx = x0 + (float32)(k * 6 + c) * caseM;
						const float32 cy = yHaut - (float32)l * caseM;
						cube({ cx, cy, murZ + epPlaque + epLettre * 0.5f }, { caseM, caseM, epLettre },
							 { 0.95f, 0.95f, 0.9f });
					}
				}
			}

			if (auto *graph = renderer->GetRenderGraph()) {
				graph->Execute(cmd);
			}
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->DrawImage(cible->GetColorResult(),
							   { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height });
			}
			rEcran->Present();
			rEcran->EndFrame();
		}
	}

	if (image == nbImages) {
		const bool ok = cible->Capture(chemin.c_str());
		std::printf("capture oeil gauche (%lld x %lld) -> %s (%s)\n", kLargeurOeil, kHauteurOeil,
					chemin.c_str(), ok ? "ok" : "echec");
	} else {
		std::printf("interrompu a l'image %d\n", image);
	}

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return (image == nbImages) ? 0 : 1;
}
