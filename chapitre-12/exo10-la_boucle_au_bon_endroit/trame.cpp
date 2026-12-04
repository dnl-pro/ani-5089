// =============================================================================
//  Chapitre 12, exo 10 : la boucle au bon endroit.
//
//  Une salle (sol, trois murs, table) avec un cube qui glisse sur la table a
//  1 unite par seconde (1000 milliemes d'unite par seconde), vue par DEUX yeux
//  (deux cameras decalees de 63 mm) rendus l'un apres l'autre dans la meme
//  cible. Il n'y a pas de module XR : seule l'image de l'oeil droit (dessine en
//  dernier) est affichee et capturee. Pas de temps fixe : 13888 us (72 im/s).
//
//  Deux versions de la boucle sont dans ce fichier :
//    - la CORRIGEE (active) : la scene est mise a jour UNE fois, puis seul le
//      rendu, qui depend de l'oeil, tourne deux fois ;
//    - la FAUTIVE (lignes commentees par un double slash suivi de la lettre F
//      et d'une espace) : la boucle des yeux entoure TOUT, mise a jour de la
//      scene comprise ; le pas de temps est applique deux fois et le cube va
//      deux fois trop vite.
//  Le releve "avant" est produit en retirant le bloc CORRIGEE et ce prefixe
//  (commandes dans la reponse) : aucune autre difference entre les deux.
//
//  Chaque trame enregistree donne une ligne :
//      trame : N, gpu : G, cpu : C, scene : S, position : P
//    gpu       temps GPU en microsecondes : compteur du moteur s'il repond, sinon
//              temps d'image complet (voir la ligne DIAG)
//    cpu       temps CPU de la trame en microsecondes (de la fin de BeginFrame
//              au debut de Present : mises a jour + enregistrement des yeux)
//    scene     nombre de mises a jour de la scene dans cette trame
//    position  deplacement du cube depuis le depart, en milliemes d'unite
//  Un trait vert sur la table marque ou le cube DOIT etre a la trame 20.
//
//  20 images de chargement (sans mouvement, non enregistrees) precedent les
//  20 trames enregistrees.
//
//  Variables d'environnement (developpement seulement) :
//      TRAME_FICHIER  fichier des 20 lignes (efface avant ecriture)
//      TRAME_IMAGE    chemin complet d'un PNG ecrit a la trame 20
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
#include <vector>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "BoucleYeux"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	const int kEchauffement = 20;			// images de chargement, sans mouvement
	const int kTrames = 20;					// trames enregistrees
	const long long kPasUs = 13888;			// pas de temps fixe en microsecondes
	const long long kVitesseMilli = 1000;	// milliemes d'unite par seconde
	const int kYeux = 2;					// pas de NK_XR_EYE_COUNT : pas de module XR
	const float32 kDemiEcartYeux = 0.0315f; // 63 mm entre les yeux
	const float32 kDepartX = -0.35f;		// position de depart du cube sur la table

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const std::string fichier = Variable("TRAME_FICHIER", "");
	const std::string imageSortie = Variable("TRAME_IMAGE", "");

	NkWindowConfig cfg;
	cfg.title = "Boucle des yeux";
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
	od.readback = true;
	od.name = "BoucleYeuxCible";

	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		std::fprintf(stderr, "cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	// Sous-systemes nommes : rendu 3D, ombres, cible hors ecran.
	NkRendererConfig cfgScene =
		NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
	cfgScene.subsystems = NK_SS_RENDER3D | NK_SS_SHADOW | NK_SS_OFFSCREEN;

	NkRenderer *renderer = NkRenderer::Create(device, cfgScene);
	if (renderer == nullptr || !renderer->Initialize()) {
		std::fprintf(stderr, "le renderer de la scene n'a pas pu s'initialiser\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}
	renderer->SetFinalColorTarget(
		rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
	renderer->SetRenderSizeOverride(devInit.width, devInit.height);

	// ---- l'etat de la scene : ce qui NE depend PAS de l'oeil ----
	double positionMilli = 0.0; // deplacement du cube depuis le depart
	int misesAJour = 0;			// mises a jour de la scene dans la trame en cours

	auto MettreAJourLaScene = [&](long long pasUs) {
		positionMilli += (double)kVitesseMilli * (double)pasUs / 1000000.0;
		++misesAJour;
	};

	// ---- ce qui DEPEND de l'oeil : la camera, puis le dessin ----
	// oeil 0 = gauche, oeil 1 = droit. La tete regarde la table depuis (0,1.1,1.6).
	auto RendreUnOeil = [&](int oeil, NkICommandBuffer *cmd, int image) {
		NkRender3D *r3d = renderer->GetRender3D();
		renderer->FlushGraphRebuilds();
		r3d->ResetFrame();

		// Vecteur "droite" de la tete : avant (0,-0.3,-1.6) normalise x haut (0,1,0).
		const NkVec3f tete = { 0.f, 1.10f, 1.60f };
		const NkVec3f regard = { 0.f, 0.80f, 0.f };
		float32 fx = regard.x - tete.x, fy = regard.y - tete.y, fz = regard.z - tete.z;
		const float32 lf = std::sqrt(fx * fx + fy * fy + fz * fz);
		fx /= lf; fy /= lf; fz /= lf;
		float32 rx = fy * 0.f - fz * 1.f; // avant x haut
		float32 ry = fz * 0.f - fx * 0.f;
		float32 rz = fx * 1.f - fy * 0.f;
		const float32 lr = std::sqrt(rx * rx + ry * ry + rz * rz);
		rx /= lr; ry /= lr; rz /= lr;
		const float32 signe = (oeil == 0) ? -1.f : 1.f;
		const float32 dx = rx * kDemiEcartYeux * signe;
		const float32 dy = ry * kDemiEcartYeux * signe;
		const float32 dz = rz * kDemiEcartYeux * signe;

		NkCamera3DData cd;
		cd.position = { tete.x + dx, tete.y + dy, tete.z + dz };
		cd.target = { regard.x + dx, regard.y + dy, regard.z + dz };
		cd.up = { 0.f, 1.f, 0.f };
		cd.fovY = 60.f;
		cd.aspect = (float32)devInit.width / (float32)devInit.height;
		cd.nearPlane = 0.05f;
		cd.farPlane = 100.f;

		NkSceneContext sctx;
		sctx.camera = NkCamera3D(cd);
		sctx.time = (float32)image / 72.f;
		r3d->SetIBLStrength(0.6f);

		NkLightDesc soleil;
		soleil.type = NkLightType::NK_DIRECTIONAL;
		soleil.direction = { -0.4f, -1.f, -0.3f };
		soleil.color = { 1.f, 0.95f, 0.85f };
		soleil.intensity = 3.f;
		soleil.castShadow = true;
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
			dc.roughness = 0.7f;
			r3d->Submit(dc);
		};

		// Sol (plan 4 x 4) et trois murs (le devant est ouvert : c'est la tete).
		NkDrawCall3D sol;
		sol.mesh = renderer->GetMeshSystem()->GetPlane();
		sol.transform = NkMat4f::Translate({ 0.f, 0.f, 0.f }) * NkMat4f::Scale({ 4.f, 1.f, 4.f });
		sol.aabb = { { -2.f, -0.01f, -2.f }, { 2.f, 0.01f, 2.f } };
		sol.tint = { 0.55f, 0.38f, 0.22f };
		sol.metallic = 0.f;
		sol.roughness = 0.7f;
		r3d->Submit(sol);

		const NkVec3f couleurMur = { 0.85f, 0.82f, 0.75f };
		cube({ 0.f, 1.25f, -1.95f }, { 4.f, 2.5f, 0.1f }, couleurMur);
		cube({ -1.95f, 1.25f, 0.f }, { 0.1f, 2.5f, 4.f }, couleurMur);
		cube({ 1.95f, 1.25f, 0.f }, { 0.1f, 2.5f, 4.f }, couleurMur);

		// La table : bloc de 1.2 x 0.75 x 0.6, dessus a y = 0.75.
		cube({ 0.f, 0.375f, 0.f }, { 1.2f, 0.75f, 0.6f }, { 0.45f, 0.30f, 0.18f });

		// Le trait vert : ou le cube DOIT etre a la trame 20 (depart + 0.277).
		cube({ kDepartX + 0.277f, 0.752f, 0.f }, { 0.012f, 0.004f, 0.5f }, { 0.1f, 0.9f, 0.2f });

		// Le cube mobile (10 cm), pose sur la table.
		cube({ kDepartX + (float32)(positionMilli / 1000.0), 0.80f, 0.f }, { 0.1f, 0.1f, 0.1f },
			 { 0.85f, 0.15f, 0.15f });

		if (auto *graph = renderer->GetRenderGraph()) {
			graph->Execute(cmd);
		}
	};

	std::vector<std::string> lignes;
	int imagesGpuValides = 0;
	int image = 0;
	bool tourne = true;

	while (tourne && fenetre.IsOpen() && image < kEchauffement + kTrames) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) {
				tourne = false;
			}
		}
		if (!tourne) break;

		++image;
		const bool enregistree = image > kEchauffement;
		const long long pas = enregistree ? kPasUs : 0; // chargement : le monde ne bouge pas
		misesAJour = 0;

		const auto debutImage = std::chrono::steady_clock::now();
		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			const auto debutCpu = std::chrono::steady_clock::now();

			// >>> CORRIGEE
			// La scene est mise a jour UNE fois ; seul le rendu est fait par oeil.
			MettreAJourLaScene(pas);
			for (int oeil = 0; oeil < kYeux; ++oeil) {
				RendreUnOeil(oeil, cmd, image);
			}
			// <<< CORRIGEE

			// >>> FAUTIVE
			//F for (int oeil = 0; oeil < kYeux; ++oeil) {
			//F 	MettreAJourLaScene(pas); // faute : le pas de temps est applique par oeil
			//F 	RendreUnOeil(oeil, cmd, image);
			//F }
			// <<< FAUTIVE

			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->DrawImage(cible->GetColorResult(),
							   { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height });
			}
			const auto finCpu = std::chrono::steady_clock::now();
			rEcran->Present();
			rEcran->EndFrame();
			const auto finImage = std::chrono::steady_clock::now();

			if (enregistree) {
				const long long cpu = (long long)std::chrono::duration<double, std::micro>(finCpu - debutCpu).count();
				const long long tempsImage = (long long)std::chrono::duration<double, std::micro>(finImage - debutImage).count();
				long long gpu = tempsImage;
				const NkRendererStats &se = rEcran->GetStats();
				if (se.gpuTimeValid) {
					gpu = (long long)((double)se.gpuTimeMs * 1000.0 + 0.5);
					++imagesGpuValides;
				}
				const long long position = (long long)std::floor(positionMilli);
				char buf[200];
				std::snprintf(buf, sizeof(buf),
							  "trame : %d, gpu : %lld, cpu : %lld, scene : %d, position : %lld",
							  image - kEchauffement, gpu, cpu, misesAJour, position);
				lignes.push_back(buf);
			}
		}

		if (image == kEchauffement + kTrames && !imageSortie.empty()) {
			const bool ok = cible->Capture(imageSortie.c_str());
			std::printf("capture trame %d -> %s (%s)\n", kTrames, imageSortie.c_str(),
						ok ? "ok" : "echec");
		}
	}

	std::printf("DIAG gpuTimeValid : %d/%d trames (sinon gpu = temps d'image)\n",
				imagesGpuValides, (int)lignes.size());
	std::FILE *f = nullptr;
	if (!fichier.empty()) {
		f = std::fopen(fichier.c_str(), "wb");
	}
	for (const std::string &l : lignes) {
		std::printf("%s\n", l.c_str());
		if (f != nullptr) std::fprintf(f, "%s\n", l.c_str());
	}
	if (f != nullptr) std::fclose(f);

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
