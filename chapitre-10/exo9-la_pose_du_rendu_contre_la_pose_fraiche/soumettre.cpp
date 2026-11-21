// =============================================================================
//  Exo 9 : la pose du rendu contre la pose fraiche.
//
//  Une couche de projection porte une POSE. Cette pose dit D'OU L'IMAGE A ETE
//  VUE, pas OU EST LA TETE. Le compositeur s'en sert pour recaler l'image :
//
//      correction = tete a l'affichage - pose portee par la couche
//
//  Le banc fait tourner la tete de 1.5 degre par image (soixante-douze images
//  par seconde dans un casque). Le rendu dure kImagesDeRendu images : entre le
//  calcul des matrices (debut du rendu) et la soumission, la tete a bouge de
//  kImagesDeRendu * 1.5 degres.
//
//  Deux versions de la soumission :
//      juste   -> on garde les vues employees au rendu et on les resoumet.
//                 La pose portee est celle du rendu : le compositeur recale
//                 d'exactement ce dont la tete a bouge. La scene est en place.
//      fraiche -> on redemande les vues juste avant de soumettre, on met la
//                 pose COURANTE dans la couche. L'image n'a pas change, mais
//                 elle porte maintenant une pose qui n'est pas celle d'ou elle
//                 a ete vue. Le compositeur ne recale presque rien, et la
//                 scene reste decalee.
//
//  Il n'y a pas de module XR dans ce kit : le compositeur est simule. Pour une
//  rotation de la tete, recaler l'image revient a la regarder depuis la
//  direction rendu + correction ; on rend donc la scene avec cette direction.
//
//  Variables d'environnement :
//      SOUMETTRE_VERSION  juste | fraiche (juste par defaut)
//      SOUMETTRE_SORTIE   dossier ou ecrire rendu.png ou fraiche.png
//                         (le dossier courant par defaut)
//  La capture est prise a la meme image du mouvement pour les deux versions.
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

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "PoseDuRendu"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	const int kImageDeCapture = 20; // la meme pour les deux versions
	const int kImageFinale = 24;
	const int kImagesDeRendu = 4;			 // duree simulee du rendu, en images
	const float32 kDegresParImage = 1.5f;	 // la tete tourne de 1.5 degre par image
	const float32 kPi = 3.14159265f;

	// La tete, en degres de lacet : elle tourne regulierement.
	float32 Tete(int image) { return kDegresParImage * (float32)image; }

	// Direction horizontale d'un lacet en degres : 0 = vers -Z.
	NkVec3f Direction(float32 lacetDegres) {
		const float32 r = lacetDegres * kPi / 180.f;
		return { std::sin(r), 0.f, -std::cos(r) };
	}

	// Ce que porte la couche soumise. poseLacet dit d'ou l'image a ete vue.
	struct CoucheSoumise {
		float32 poseLacet = 0.f;
	};

	// Le compositeur simule : l'image a ete dessinee vue depuis contenuLacet ;
	// il la recale de (tete a l'affichage - pose portee par la couche).
	float32 Compositeur(float32 contenuLacet, const CoucheSoumise &couche,
						float32 teteAffichage) {
		return contenuLacet + (teteAffichage - couche.poseLacet);
	}

	// -- Le dessin --──────────────────────────────────────────────────────────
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

	// La scene : un sol, des monuments (piliers) a des directions fixes du
	// monde, et un repere vert ACCROCHE A LA CAMERA, donc toujours au centre de
	// l'image. Le pilier rouge est dans la direction ou regarde la tete a
	// l'affichage, a l'image de capture : quand la scene est en place, il est
	// pile sous le repere vert.
	void DessinerLaScene(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &tete,
						 float32 lacetCamera, float32 lacetCible) {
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

		// les monuments, tous les 15 degres, a quatre metres de la tete
		for (int i = -4; i <= 8; ++i) {
			const float32 lacet = 15.f * (float32)i;
			const NkVec3f d = Direction(lacet);
			const NkVec3f c = { tete.x + d.x * 4.f, 1.25f, tete.z + d.z * 4.f };
			const float32 k = (float32)(i + 4) / 12.f;
			Dessiner(r3d, meshes->GetCube(), c, { 0.30f, 2.50f, 0.30f },
					 { 0.30f + 0.40f * k, 0.45f, 0.85f - 0.45f * k });
		}

		// le pilier rouge : la ou regarde la tete a l'affichage
		{
			const NkVec3f d = Direction(lacetCible);
			const NkVec3f c = { tete.x + d.x * 5.f, 1.50f, tete.z + d.z * 5.f };
			Dessiner(r3d, meshes->GetCube(), c, { 0.20f, 3.00f, 0.20f },
					 { 0.90f, 0.12f, 0.10f });
		}

		// le repere vert, accroche a la camera : une croix a 2.5 m devant
		{
			const NkVec3f d = Direction(lacetCamera);
			const NkVec3f c = { tete.x + d.x * 2.5f, tete.y, tete.z + d.z * 2.5f };
			Dessiner(r3d, meshes->GetCube(), c, { 0.02f, 0.60f, 0.02f },
					 { 0.10f, 0.95f, 0.20f });
			Dessiner(r3d, meshes->GetCube(), c, { 0.60f, 0.02f, 0.02f },
					 { 0.10f, 0.95f, 0.20f });
		}
	}

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const bool versionFraiche = Variable("SOUMETTRE_VERSION", "juste") == "fraiche";
	const std::string dossier = Variable("SOUMETTRE_SORTIE", ".");
	const std::string chemin = dossier + (versionFraiche ? "/fraiche.png" : "/rendu.png");

	NkWindowConfig cfg;
	cfg.title = "Pose du rendu contre pose fraiche";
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
	od.name = "SoumettreCible";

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
	// Direction ou regarde la tete a l'affichage, a l'image de capture.
	const float32 lacetCible = Tete(kImageDeCapture + kImagesDeRendu);

	int image = 0;
	bool tourne = true;

	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) {
				tourne = false;
			}
		}
		if (!tourne) break;

		++image;

		// 1. Le calcul des matrices : la tete est ici, et le rendu commence.
		const float32 teteAuRendu = Tete(image);
		const float32 lacetDesVuesDuRendu = teteAuRendu; // vues employees au rendu

		// 2. Le rendu dure kImagesDeRendu images : la tete a bouge.
		const float32 teteALaSoumission = Tete(image + kImagesDeRendu);

		// 3. La soumission de la couche.
		CoucheSoumise couche;
		//
		//  La version FAUTIVE (fraiche) : on redemande les vues juste avant de
		//  soumettre, et on met la pose COURANTE dans la couche. L'image a ete
		//  dessinee depuis teteAuRendu, mais la couche pretend qu'elle a ete
		//  vue depuis teteALaSoumission :
		//
		//      couche.poseLacet = teteALaSoumission;
		//
		if (versionFraiche) {
			// Copie executable du commentaire ci-dessus, gardee pour produire
			// fraiche.png.
			couche.poseLacet = teteALaSoumission;
		} else {
			// La version JUSTE : on garde les vues employees au rendu et on les
			// resoumet. La pose portee dit d'ou l'image a vraiment ete vue.
			couche.poseLacet = lacetDesVuesDuRendu;
		}

		// 4. Le compositeur recale l'image pour la tete a l'affichage.
		const float32 teteAffichage = teteALaSoumission;
		const float32 lacetAffiche =
			Compositeur(lacetDesVuesDuRendu, couche, teteAffichage);

		// 5. Dessiner la scene vue depuis ce que le compositeur affiche.
		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();

			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();

			const NkVec3f avant = Direction(lacetAffiche);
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
			sctx.time = (float32)image / 72.f;
			r3d->SetIBLStrength(0.35f);

			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.5f, -1.f, -0.35f };
			soleil.color = { 1.f, 0.96f, 0.88f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);
			DessinerLaScene(r3d, renderer->GetMeshSystem(), positionTete, lacetAffiche,
							lacetCible);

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

		// 6. La capture, au meme moment du mouvement dans les deux versions.
		if (image == kImageDeCapture) {
			const bool ok = cible->Capture(chemin.c_str());
			std::printf(
				"image %d : tete au rendu %.1f, tete a la soumission %.1f, pose de la "
				"couche %.1f, image affichee depuis %.1f, ecart avec la tete %.1f\n",
				image, (double)teteAuRendu, (double)teteALaSoumission,
				(double)couche.poseLacet, (double)lacetAffiche,
				(double)(teteAffichage - lacetAffiche));
			std::printf("capture image %d -> %s (%s)\n", image, chemin.c_str(),
						ok ? "ok" : "echec");
		}

		if (image >= kImageFinale) {
			tourne = false;
		}
	}

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
