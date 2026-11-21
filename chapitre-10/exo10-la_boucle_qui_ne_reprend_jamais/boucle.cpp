// =============================================================================
//  Exo 10 : la boucle qui ne reprend jamais.
//
//  La boucle complete du chapitre, six gestes dans l'ordre, a chaque trame :
//      1. pomper les evenements
//      2. attendre la trame            (Attendre)
//      3. commencer la trame           (Commencer)
//      4. synchroniser les actions
//      5. dessiner si shouldRender     (conditionnel rendu)
//      6. finir la trame               (Finir)
//
//  Une pause est simulee : shouldRender est force a faux pendant cinq trames
//  (6 a 10), puis remis a vrai a la trame 11.
//
//  Version FAUTIVE (avant) : la fin de trame est a l'interieur du test de
//  rendu. Aux trames 6 a 10 on a commence une trame et on ne la finit pas.
//  L'attente suivante ne revient jamais : la boucle est bloquee, meme quand
//  shouldRender repasse a vrai. Aucun message ne le dit.
//
//  Version JUSTE (apres) : la fin de trame est appelee a chaque tour, hors du
//  test de rendu.
//
//  Il n'y a pas de module XR dans ce kit : le systeme de trames est simule par
//  une petite machine a trois etats (REPOS, ATTENDUE, COMMENCEE). Quand le
//  systeme ne peut plus servir une trame, le compositeur continue d'afficher
//  la derniere couche recue : l'ecran est fige.
//
//  Variables d'environnement :
//      BOUCLE_VERSION  avant | apres (apres par defaut)
//      BOUCLE_SORTIE   dossier ou ecrire la capture (avant.png ou apres.png) et,
//                      pour la version avant, journal.txt (dossier courant par
//                      defaut)
//  La capture est prise a la trame 20, pour les deux versions.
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

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "BoucleDeTrame"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	const int kTrames = 20;
	const int kPremiereTramePause = 6;
	const int kDerniereTramePause = 10; // cinq trames de pause
	const int kTrameDeCapture = 20;
	const float32 kDegresParTrame = 1.5f;
	const float32 kPi = 3.14159265f;

	// -- Le systeme de trames simule -----------------------------------------
	struct SystemeDeTrames {
		enum class Etat { Repos, Attendue, Commencee };
		Etat etat = Etat::Repos;

		// Attendre : impossible tant qu'une trame commencee n'est pas finie.
		bool Attendre() {
			if (etat != Etat::Repos) return false;
			etat = Etat::Attendue;
			return true;
		}
		bool Commencer() {
			if (etat != Etat::Attendue) return false;
			etat = Etat::Commencee;
			return true;
		}
		bool Finir() {
			if (etat != Etat::Commencee) return false;
			etat = Etat::Repos;
			return true;
		}
	};

	float32 Tete(int trame) { return kDegresParTrame * (float32)trame; }

	NkVec3f Direction(float32 lacetDegres) {
		const float32 r = lacetDegres * kPi / 180.f;
		return { std::sin(r), 0.f, -std::cos(r) };
	}

	// 4. La synchronisation des actions : ici, on lit la pose de la tete.
	float32 SynchroniserLesActions(int trame) { return Tete(trame); }

	// -- Le dessin ------------------------------------------------------------
	void Dessiner(NkRender3D *r3d, NkMeshHandle mesh, const NkVec3f &centre,
				  const NkVec3f &taille, const NkVec3f &teinte) {
		NkDrawCall3D dc;
		dc.mesh = mesh;
		dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
		dc.aabb = { { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f,
					  centre.z - taille.z * 0.5f },
					{ centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f,
					  centre.z + taille.z * 0.5f } };
		dc.tint = teinte;
		dc.metallic = 0.f;
		dc.roughness = 0.7f;
		r3d->Submit(dc);
	}

	// Ce que le compositeur affiche : la derniere couche recue, donc la scene
	// vue depuis la trame affichee. Un compteur de vingt cubes, accroche a la
	// camera, s'allume jusqu'au numero de cette trame : on lit d'un coup d'oeil
	// de quelle trame vient l'image.
	void DessinerLaScene(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &tete,
						 int trameAffichee) {
		const float32 lacet = Tete(trameAffichee);

		{ // le sol
			NkDrawCall3D dc;
			dc.mesh = meshes->GetPlane();
			dc.transform = NkMat4f::Scale({ 20.f, 1.f, 20.f });
			dc.aabb = { { -10.f, 0.f, -10.f }, { 10.f, 0.f, 10.f } };
			dc.castShadow = false;
			dc.tint = { 0.38f, 0.36f, 0.34f };
			dc.metallic = 0.f;
			dc.roughness = 1.f;
			r3d->Submit(dc);
		}

		// les monuments, fixes dans le monde
		for (int i = -2; i <= 6; ++i) {
			const float32 l = 15.f * (float32)i;
			const NkVec3f d = Direction(l);
			const NkVec3f c = { tete.x + d.x * 4.f, 1.25f, tete.z + d.z * 4.f };
			const float32 k = (float32)(i + 2) / 8.f;
			Dessiner(r3d, meshes->GetCube(), c, { 0.30f, 2.50f, 0.30f },
					 { 0.30f + 0.40f * k, 0.45f, 0.85f - 0.45f * k });
		}

		// le compteur de trames, accroche a la camera
		const NkVec3f avant = Direction(lacet);
		const NkVec3f droite = { std::cos(lacet * kPi / 180.f), 0.f,
								 std::sin(lacet * kPi / 180.f) };
		for (int i = 0; i < kTrames; ++i) {
			const float32 lateral = ((float32)i - 9.5f) * 0.11f;
			const NkVec3f c = { tete.x + avant.x * 2.0f + droite.x * lateral,
								tete.y - 0.55f,
								tete.z + avant.z * 2.0f + droite.z * lateral };
			const bool allume = (i < trameAffichee);
			Dessiner(r3d, meshes->GetCube(), c, { 0.09f, 0.09f, 0.09f },
					 allume ? NkVec3f{ 0.10f, 0.90f, 0.20f } : NkVec3f{ 0.15f, 0.15f, 0.15f });
		}
	}

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const bool versionAvant = Variable("BOUCLE_VERSION", "apres") == "avant";
	const std::string dossier = Variable("BOUCLE_SORTIE", ".");
	const std::string chemin = dossier + (versionAvant ? "/avant.png" : "/apres.png");

	std::FILE *journal = nullptr;
	if (versionAvant) {
		journal = std::fopen((dossier + "/journal.txt").c_str(), "w");
		if (journal == nullptr) {
			std::fprintf(stderr, "impossible d'ecrire journal.txt\n");
			return 1;
		}
	}

	NkWindowConfig cfg;
	cfg.title = "Boucle de trame";
	cfg.width = 1280;
	cfg.height = 720;
	cfg.centered = true;
	cfg.vsync = true;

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

	NkRendererConfig cfgEcran =
		NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
	NkRenderer *rEcran = NkRenderer::Create(device, cfgEcran);
	if (rEcran == nullptr || !rEcran->Initialize()) {
		std::fprintf(stderr, "le renderer d'ecran n'a pas pu s'initialiser\n");
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	NkOffscreenDesc od;
	od.width = devInit.width;
	od.height = devInit.height;
	od.hasDepth = true;
	od.hdr = false;
	od.colorFmt = NkGPUFormat::NK_RGBA8_UNORM;
	od.readable = true;
	od.readback = true; // sans quoi Capture() ne peut rien relire
	od.name = "BoucleCible";

	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		std::fprintf(stderr, "cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	NkRendererConfig cfgScene =
		NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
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
	// Les deux appels : ou dessiner, et en quelle taille.
	renderer->SetFinalColorTarget(
		rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
	renderer->SetRenderSizeOverride(devInit.width, devInit.height);

	const NkVec3f positionTete = { 0.f, 1.6f, 0.f };

	SystemeDeTrames systeme;
	int trameAffichee = 0; // la derniere trame dont une couche a ete soumise
	int trame = 0;
	bool tourne = true;

	while (tourne && fenetre.IsOpen() && trame < kTrames) {
		// 1. Pomper les evenements.
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) {
				tourne = false;
			}
		}
		if (!tourne) break;

		++trame;
		int rend = 0;
		int debut = 0;
		int fin = 0;

		// 2. Attendre la trame. Si le systeme refuse, la boucle est bloquee :
		//    aucun des gestes suivants n'a lieu, et aucun message n'est emis.
		if (systeme.Attendre()) {
			// 3. Commencer la trame.
			debut = systeme.Commencer() ? 1 : 0;

			// 4. Synchroniser les actions.
			(void)SynchroniserLesActions(trame);

			// 5. Le conditionnel de rendu : shouldRender est force a faux
			//    pendant la pause simulee.
			const bool shouldRender =
				!(trame >= kPremiereTramePause && trame <= kDerniereTramePause);

			//
			//  La version FAUTIVE (avant) : la fin de trame est a l'interieur
			//  du test de rendu. Quand shouldRender est faux, on a commence la
			//  trame et on ne la finit jamais :
			//
			//      if (shouldRender) {
			//          // dessiner, soumettre les couches
			//          Finir();
			//      }
			//
			if (versionAvant) {
				// Copie executable du commentaire ci-dessus, gardee pour
				// produire avant.png et le journal.
				if (shouldRender) {
					rend = 1;
					trameAffichee = trame; // la couche soumise devient l'image affichee
					fin = systeme.Finir() ? 1 : 0;
				}
			} else {
				// La version JUSTE : on dessine seulement si shouldRender, mais
				// la fin de trame est appelee a chaque tour, hors du test.
				if (shouldRender) {
					rend = 1;
					trameAffichee = trame;
				}
				// 6. Finir la trame, toujours.
				fin = systeme.Finir() ? 1 : 0;
			}
		}

		std::printf("trame : %d, rend : %d, debut : %d, fin : %d\n", trame, rend, debut, fin);
		if (journal != nullptr) {
			std::fprintf(journal, "trame : %d, rend : %d, debut : %d, fin : %d\n", trame, rend,
						 debut, fin);
			std::fflush(journal);
		}

		// Ce que le compositeur affiche : la derniere couche recue.
		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();

			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();

			const NkVec3f avant = Direction(Tete(trameAffichee));
			NkCamera3DData cd;
			cd.position = positionTete;
			cd.target = { positionTete.x + avant.x * 10.f, positionTete.y,
						  positionTete.z + avant.z * 10.f };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 60.f;
			cd.aspect = (float32)devInit.width / (float32)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 100.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)trame / 72.f;
			r3d->SetIBLStrength(0.35f);

			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.5f, -1.f, -0.35f };
			soleil.color = { 1.f, 0.96f, 0.88f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);
			DessinerLaScene(r3d, renderer->GetMeshSystem(), positionTete, trameAffichee);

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

		// La capture, a la meme trame dans les deux versions.
		if (trame == kTrameDeCapture) {
			const bool ok = cible->Capture(chemin.c_str());
			std::printf("capture trame %d (image affichee : trame %d) -> %s (%s)\n", trame,
						trameAffichee, chemin.c_str(), ok ? "ok" : "echec");
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(80));
	}

	if (journal != nullptr) {
		std::fclose(journal);
	}
	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
