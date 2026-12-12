// =============================================================================
//  Chapitre 13, exo 9 : avancer sans plonger sous le sol.
//
//  La locomotion est un DECALAGE DE MONDE (worldOffset) : on n'ecrit JAMAIS dans la
//  pose suivie (tete, mains). Les poses lues restent la verite ; avant de construire la
//  camera, et pour TOUT ce qui est ancre dans le monde (ici les deux mains), on leur
//  ajoute le decalage.
//
//  Il n'y a pas de casque : la tete est simulee par une pose suivie fixe (position,
//  tangage, roulis), le manche par des variables d'environnement, le pas de temps est fixe.
//
//  Deux versions du calcul de la direction d'avance, choisies au lancement (aucune
//  recompilation) :
//    LOCOMOTION=naturelle   la direction du regard employee telle quelle : elle plonge quand
//                           on regarde en bas, monte quand on regarde en haut, roule si la
//                           tete est inclinee (la droite est celle de l'orientation, donc
//                           inclinee), et ne se protege pas du regard vertical.
//    LOCOMOTION=corrigee    (defaut) aplatissement (y = 0), renormalisation, droite par un quart
//                           de tour dans le plan horizontal, garde-fou du regard vertical.
//
//  Variables d'environnement (developpement seulement) :
//      LOCOMOTION   naturelle | corrigee (defaut corrigee)
//      MAINS        decalees (defaut) | restees : "restees" n'applique le decalage qu'a la camera
//      PITCH        tangage de la tete en degres (defaut -60 : regarde ses pieds)
//      ROLL         roulis de la tete en degres (defaut 0)
//      STICK_X      axe droite du manche, de -1000 a 1000 (defaut 0)
//      STICK_Y      axe avant du manche, de -1000 a 1000 (defaut 1000)
//      IMAGES       nombre d'images (defaut 60 : 0,83 s a 72 im/s)
//      IMAGE_OUT    chemin complet du PNG ecrit a la derniere image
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
#include <algorithm>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "Locomotion"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

	const float32 kVitesse = 2.5f;		  // m/s, la vitesse maximale du chapitre
	const float32 kPas = 0.013888f;		  // 13888 us : une trame a 72 images/s (pas fixe)
	const float32 kPasMax = 0.25f;		  // un pas de temps est borne a un quart de seconde
	const float32 kZoneMorte = 0.15f;	  // zone morte du manche, retiree (pas seuillee)

	// Zone morte RETIREE : repart de zero au seuil, atteint 1 a fond, garde le signe.
	float32 AxeSansZoneMorte(float32 v) {
		const float32 a = std::fabs(v);
		if (a < kZoneMorte) return 0.f;
		const float32 r = (a - kZoneMorte) / (1.f - kZoneMorte);
		return (v < 0.f) ? -r : r;
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const bool corrigee = (Variable("LOCOMOTION", "corrigee") != "naturelle");
	const bool mainsDecalees = (Variable("MAINS", "decalees") != "restees");
	const float32 pitch = (float32)std::atof(Variable("PITCH", "-60").c_str()) * 3.14159265f / 180.f;
	const float32 roll = (float32)std::atof(Variable("ROLL", "0").c_str()) * 3.14159265f / 180.f;
	const float32 stickX = AxeSansZoneMorte((float32)std::atof(Variable("STICK_X", "0").c_str()) / 1000.f);
	const float32 stickY = AxeSansZoneMorte((float32)std::atof(Variable("STICK_Y", "1000").c_str()) / 1000.f);
	const int nbImages = std::max(1, std::atoi(Variable("IMAGES", "60").c_str()));
	const std::string chemin = Variable("IMAGE_OUT", "locomotion.png");

	NkWindowConfig cfg;
	cfg.title = "Locomotion";
	cfg.width = 1280;
	cfg.height = 720;
	cfg.centered = true;
	cfg.vsync = false;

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
	od.name = "LocomotionCible";

	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		std::fprintf(stderr, "cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	// Puis le renderer de la scene, avec ses sous-systemes NOMMES (aucun laisse
	// au defaut) : seul le dessin 3D de mailles est utile, avec la cible hors
	// ecran pour la capture.
	NkRendererConfig cfgScene =
		NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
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
	// Les deux appels : ou dessiner, et en quelle taille.
	renderer->SetFinalColorTarget(
		rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
	renderer->SetRenderSizeOverride(devInit.width, devInit.height);


	// ---- la pose SUIVIE (la verite : on ne l'ecrit jamais) ----
	// Tete a 1,70 m du sol, regard vers -z, incline de "pitch" et de "roll".
	const NkVec3f teteSuivie = { 0.f, 1.70f, 0.f };
	const NkVec3f mainGaucheSuivie = { -0.25f, 1.10f, -0.45f };
	const NkVec3f mainDroiteSuivie = { 0.25f, 1.10f, -0.45f };
	// Ce que donne l'orientation (yaw = 0) : avant, droite, haut de la tete.
	const float32 cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
	const NkVec3f avantTete = { 0.f, sp, -cp };
	const NkVec3f droiteH = { 1.f, 0.f, 0.f };
	const NkVec3f hautH = { 0.f, cp, sp }; // haut de la tete avant le roulis
	const NkVec3f droiteTete = { cr * droiteH.x + sr * hautH.x, cr * droiteH.y + sr * hautH.y, cr * droiteH.z + sr * hautH.z };
	const NkVec3f hautTete = { cr * hautH.x - sr * droiteH.x, cr * hautH.y - sr * droiteH.y, cr * hautH.z - sr * droiteH.z };

	// ---- le decalage de monde : seul etat que la locomotion modifie ----
	const NkVec3f depart = { 0.f, 0.f, 1.5f }; // l'utilisateur demarre a 1,5 m du mur du fond
	NkVec3f worldOffset = depart;

	int image = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen() && image < nbImages) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
		}
		if (!tourne) break;
		++image;

		// Pas de temps BORNE avant toute multiplication par la vitesse.
		float32 dt = kPas;
		if (dt < 0.f || dt > kPasMax) dt = kPas;

		// ---- la locomotion : un decalage de monde, jamais une ecriture de pose ----
		if (corrigee) {
			NkVec3f plat = { avantTete.x, 0.f, avantTete.z }; // aplatissement : on met y a zero
			const float32 longueur = std::sqrt(plat.x * plat.x + plat.z * plat.z);
			if (longueur > 1e-4f) { // garde-fou : regard vertical, le deplacement reste inoperant
				plat = { plat.x / longueur, 0.f, plat.z / longueur }; // renormalisation
				const NkVec3f droitePlate = { -plat.z, 0.f, plat.x }; // quart de tour dans le plan horizontal
				const float32 d = kVitesse * dt;
				worldOffset.x += (plat.x * stickY + droitePlate.x * stickX) * d;
				worldOffset.z += (plat.z * stickY + droitePlate.z * stickX) * d;
			}
		} else {
			const float32 d = kVitesse * dt; // la version naturelle : avant et droite de l'orientation, tels quels
			worldOffset.x += (avantTete.x * stickY + droiteTete.x * stickX) * d;
			worldOffset.y += (avantTete.y * stickY + droiteTete.y * stickX) * d;
			worldOffset.z += (avantTete.z * stickY + droiteTete.z * stickX) * d;
		}

		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();
			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();

			// La camera : pose suivie + decalage de monde (la pose suivie n'est pas modifiee).
			const NkVec3f oeil = { teteSuivie.x + worldOffset.x, teteSuivie.y + worldOffset.y, teteSuivie.z + worldOffset.z };
			NkCamera3DData cd;
			cd.position = oeil;
			cd.target = { oeil.x + avantTete.x, oeil.y + avantTete.y, oeil.z + avantTete.z };
			cd.up = hautTete;
			cd.fovY = 90.f;
			cd.aspect = (float32)devInit.width / (float32)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 200.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)image * kPas;
			r3d->SetIBLStrength(0.6f);

			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.4f, -1.f, -0.3f };
			soleil.color = { 1.f, 0.95f, 0.85f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);

			auto cube = [&](NkVec3f centre, NkVec3f taille, NkVec3f couleur) {
				NkDrawCall3D dc;
				dc.mesh = renderer->GetMeshSystem()->GetCube();
				dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
				dc.aabb = { { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f },
							{ centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f } };
				dc.tint = couleur;
				dc.metallic = 0.f;
				dc.roughness = 0.7f;
				r3d->Submit(dc);
			};

			// >>> MONDE : ce qui est ancre dans le monde ne bouge jamais (la salle et ses reperes)
			NkDrawCall3D sol;
			sol.mesh = renderer->GetMeshSystem()->GetPlane();
			sol.transform = NkMat4f::Translate({ 0.f, 0.f, 0.f }) * NkMat4f::Scale({ 6.f, 1.f, 8.f });
			sol.aabb = { { -3.f, -0.01f, -4.f }, { 3.f, 0.01f, 4.f } };
			sol.tint = { 0.55f, 0.38f, 0.22f };
			sol.metallic = 0.f;
			sol.roughness = 0.8f;
			r3d->Submit(sol);
			const NkVec3f mur = { 0.85f, 0.82f, 0.75f };
			cube({ 0.f, 1.25f, -4.05f }, { 6.2f, 2.5f, 0.1f }, mur);
			cube({ -3.05f, 1.25f, 0.f }, { 0.1f, 2.5f, 8.2f }, mur);
			cube({ 3.05f, 1.25f, 0.f }, { 0.1f, 2.5f, 8.2f }, mur);
			// des plots au sol tous les 1,5 m, pour voir le deplacement
			for (int k = 0; k < 5; ++k) {
				cube({ -1.f, 0.1f, 1.5f - 1.5f * (float32)k }, { 0.2f, 0.2f, 0.2f }, { 0.2f, 0.4f, 0.9f });
				cube({ 1.f, 0.1f, 1.5f - 1.5f * (float32)k }, { 0.2f, 0.2f, 0.2f }, { 0.9f, 0.7f, 0.1f });
			}
			// <<< MONDE

			// >>> MAINS : ancrees dans le monde, donc elles recoivent AUSSI le decalage.
			// Avec MAINS=restees, on n'applique le decalage qu'a la camera : les mains restent ou le monde etait.
			const NkVec3f d = mainsDecalees ? worldOffset : depart;
			cube({ mainGaucheSuivie.x + d.x, mainGaucheSuivie.y + d.y, mainGaucheSuivie.z + d.z }, { 0.10f, 0.10f, 0.10f }, { 0.9f, 0.1f, 0.1f });
			cube({ mainDroiteSuivie.x + d.x, mainDroiteSuivie.y + d.y, mainDroiteSuivie.z + d.z }, { 0.10f, 0.10f, 0.10f }, { 0.1f, 0.9f, 0.1f });
			// <<< MAINS

			if (auto *graph = renderer->GetRenderGraph()) {
				graph->Execute(cmd);
			}
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->DrawImage(cible->GetColorResult(), { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height });
			}
			rEcran->Present();
			rEcran->EndFrame();
		}
	}

	std::printf("locomotion : %s, mains : %s, pitch : %.0f, images : %d\n", corrigee ? "corrigee" : "naturelle",
				mainsDecalees ? "decalees" : "restees", pitch * 180.f / 3.14159265f, image);
	std::printf("decalage de monde : %.3f %.3f %.3f, hauteur des yeux : %.3f m\n", worldOffset.x, worldOffset.y,
				worldOffset.z, teteSuivie.y + worldOffset.y);
	const bool ok = cible->Capture(chemin.c_str());
	std::printf("capture -> %s (%s)\n", chemin.c_str(), ok ? "ok" : "echec");

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
