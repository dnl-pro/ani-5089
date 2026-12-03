// =============================================================================
//  Chapitre 4, exo 25 : la lumiere qui change tout.
//
//  Une piece (sol, trois murs, cote camera ouvert) avec une table et deux
//  objets dessus, eclairee par un soleil. On change UN SEUL reglage du soleil
//  a la fois, la camera ne bouge pas, et on prend une capture a chaque fois.
//
//  Soleil de depart : direction (-0.4, -1, -0.3), couleur (1, 0.95, 0.85),
//  intensite 3, castShadow = true.
//
//  Les trois reglages essayes (un seul different du depart a chaque fois) :
//      direction : (0.6, -0.2, -1.0)  au lieu de (-0.4, -1, -0.3)   -> direction.png
//      intensite : 0.5                au lieu de 3                  -> intensite.png
//      ombres    : castShadow = false au lieu de true               -> ombres.png
//
//  Les ombres ne sont calculees que si le renderer allume NK_SS_SHADOW en plus
//  de NK_SS_RENDER3D : voir la configuration du renderer de scene plus bas.
//
//  Variables d'environnement (developpement seulement) :
//      LUMIERE_REGLAGE  depart (defaut) | direction | intensite | ombres
//      LUMIERE_SORTIE   chemin complet du PNG a ecrire (<reglage>.png par defaut)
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

static void ConfigureAppData(NkAppData &d) { d.appName = "Lumiere"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	const int kImageDeCapture = 8;
	const int kImages = 10;

	// Le soleil de depart et les trois essais.
	struct Reglage {
		NkVec3f direction;
		float32 intensite;
		bool ombres;
	};
	const Reglage kDepart = { { -0.4f, -1.f, -0.3f }, 3.f, true };
	const Reglage kDirection = { { 0.6f, -0.2f, -1.f }, 3.f, true };  // seule la direction change
	const Reglage kIntensite = { { -0.4f, -1.f, -0.3f }, 0.5f, true }; // seule l'intensite change
	const Reglage kOmbres = { { -0.4f, -1.f, -0.3f }, 3.f, false };	   // seules les ombres changent

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const std::string nom = Variable("LUMIERE_REGLAGE", "depart");
	const std::string chemin = Variable("LUMIERE_SORTIE", (nom + ".png").c_str());

	Reglage reglage = kDepart;
	if (nom == "direction") {
		reglage = kDirection;
	} else if (nom == "intensite") {
		reglage = kIntensite;
	} else if (nom == "ombres") {
		reglage = kOmbres;
	} else if (nom != "depart") {
		std::fprintf(stderr, "reglage inconnu : %s (depart, direction, intensite, ombres)\n",
					 nom.c_str());
		return 1;
	}

	NkWindowConfig cfg;
	cfg.title = "Lumiere";
	cfg.width = 1280;
	cfg.height = 720;
	cfg.centered = true;
	cfg.vsync = true;

	NkWindow fenetre(cfg);
	if (!fenetre.IsValid()) {
		std::fprintf(stderr, "la fenetre n'a pas pu s'ouvrir\n");
		return 1;
	}

	// Le peripherique d'abord.
	NkDeviceInitInfo devInit{};
	devInit.surface = fenetre.GetSurfaceDesc();
	devInit.width = fenetre.GetSize().x;
	devInit.height = fenetre.GetSize().y;

	NkIDevice *device = NkDeviceFactory::CreateAutoDetect(devInit);
	if (device == nullptr) {
		std::fprintf(stderr, "aucune API graphique disponible\n");
		return 1;
	}

	// Un renderer d'ecran 2D : il ne sert qu'a afficher et a capturer l'image.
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
	od.name = "LumiereCible";

	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		std::fprintf(stderr, "cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	// Puis le renderer de la scene, avec ses sous-systemes nommes : le dessin
	// de mailles en 3D (NK_SS_RENDER3D) ET les ombres (NK_SS_SHADOW). Sans
	// NK_SS_SHADOW, castShadow = false ne changerait rien : il n'y aurait pas
	// d'ombre au depart.
	NkRendererConfig cfgScene =
		NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
	cfgScene.Enable(NK_SS_RENDER3D);
	cfgScene.Enable(NK_SS_SHADOW);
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

	int image = 0;
	bool tourne = true;

	while (tourne && fenetre.IsOpen() && image < kImages) {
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

			// La camera : debout a l'entree, regardant la table.
			NkCamera3DData cd;
			// Immobile pour les quatre captures.
			cd.position = { 1.2f, 1.60f, 0.3f };
			cd.target = { 0.f, 0.80f, -1.5f };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 60.f;
			cd.aspect = (float32)devInit.width / (float32)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 200.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)image / 60.f;
			r3d->SetIBLStrength(0.35f);

			// Le soleil : une lumiere directionnelle.
			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = reglage.direction;
			soleil.color = { 1.f, 0.95f, 0.85f };
			soleil.intensity = reglage.intensite;
			soleil.castShadow = reglage.ombres;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);

			// >>> PIECE
			// Une boite = le cube de GetCube() (de -0.5 a +0.5) mis a l'echelle
			// et deplace ; sa boite englobante est en coordonnees du monde.
			auto boite = [&](NkVec3f c, NkVec3f t, NkVec3f couleur, bool ombre) {
				NkDrawCall3D dc;
				dc.mesh = renderer->GetMeshSystem()->GetCube();
				dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale(t);
				dc.aabb = { { c.x - t.x * 0.5f, c.y - t.y * 0.5f, c.z - t.z * 0.5f },
							{ c.x + t.x * 0.5f, c.y + t.y * 0.5f, c.z + t.z * 0.5f } };
				dc.castShadow = ombre;
				dc.tint = couleur;
				dc.metallic = 0.f;
				dc.roughness = 0.6f;
				r3d->Submit(dc);
			};

			const NkVec3f mur = { 0.85f, 0.82f, 0.75f };
			const NkVec3f bois = { 0.55f, 0.38f, 0.22f };
			const NkVec3f tablec = { 0.80f, 0.70f, 0.50f };

			// La salle : sol de 4 m x 3.5 m, murs de 2.5 m (ils recoivent les
			// ombres mais n'en projettent pas).
			boite({ 0.f, -0.05f, -1.25f }, { 4.2f, 0.1f, 3.5f }, bois, false);	 // sol
			boite({ 0.f, 1.25f, -3.05f }, { 4.2f, 2.5f, 0.1f }, mur, false);	 // mur du fond
			boite({ -2.05f, 1.25f, -1.25f }, { 0.1f, 2.5f, 3.5f }, mur, false); // mur gauche
			boite({ 2.05f, 1.25f, -1.25f }, { 0.1f, 2.5f, 3.5f }, mur, false);	// mur droit

			// La table : plateau a 0.75 m du sol, quatre pieds.
			boite({ 0.f, 0.725f, -1.5f }, { 1.4f, 0.05f, 0.8f }, tablec, true);
			for (int sx = -1; sx <= 1; sx += 2) {
				for (int sz = -1; sz <= 1; sz += 2) {
					boite({ 0.65f * (float32)sx, 0.35f, -1.5f + 0.35f * (float32)sz },
						  { 0.06f, 0.70f, 0.06f }, tablec, true);
				}
			}

			// Deux objets sur la table : un cube rouge, un cube bleu plus petit.
			boite({ 0.20f, 0.90f, -1.5f }, { 0.30f, 0.30f, 0.30f }, { 0.80f, 0.15f, 0.12f }, true);
			boite({ -0.30f, 0.875f, -1.4f }, { 0.25f, 0.25f, 0.25f }, { 0.15f, 0.30f, 0.75f }, true);
			// <<< PIECE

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

		if (image == kImageDeCapture) {
			const bool ok = cible->Capture(chemin.c_str());
			std::printf("reglage %s : direction (%.2f, %.2f, %.2f), intensite %.2f, ombres %s\n",
						nom.c_str(), (double)reglage.direction.x, (double)reglage.direction.y,
						(double)reglage.direction.z, (double)reglage.intensite,
						reglage.ombres ? "oui" : "non");
			std::printf("capture image %d -> %s (%s)\n", image, chemin.c_str(),
						ok ? "ok" : "echec");
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(40));
	}

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
