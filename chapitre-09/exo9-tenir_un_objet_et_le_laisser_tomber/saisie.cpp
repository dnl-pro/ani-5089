// =============================================================================
//  Exo 9 : tenir un objet a la main, et le laisser tomber.
//
//  Un cube est fixe a la pose de la PAUME de la main droite quand l'action
//  « saisir » est vraie. Pas de casque ici : la main et la gachette sont
//  simulees, de facon deterministe, image par image (60 images par seconde).
//
//  Le geste est le meme pour les deux versions :
//      - le cube est en suspension dans la main au depart ;
//      - la gachette est enfoncee des la premiere image (c'est un FRONT : on
//        compare avec 0) et tenue jusqu'a l'image 40, puis relachee ;
//      - la main derive doucement vers la droite et vers le haut.
//  Les deux captures sont prises a la meme image du geste : l'image 20.
//
//  Version choisie par la variable d'environnement SAISIE_VERSION :
//      front   -> la mauvaise version, qui sert a produire front.png
//      niveau  -> la bonne version (par defaut), qui produit niveau.png
//  SAISIE_SORTIE donne le dossier ou ecrire le PNG (le dossier courant par
//  defaut).
//
//  Le cube se pose sur la PAUME (GRIP), jamais sur la VISEE (AIM) : la visee
//  est decalee de quelques centimetres, et le cube flotterait a cote de la
//  main. La visee est dessinee en orange pour qu'on voie qu'elle est ailleurs.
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

static void ConfigureAppData(NkAppData &d) { d.appName = "SaisieObjet"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	const int kImageDeCapture = 20; // la meme pour les deux versions
	const int kImageFinale = 60;
	const int kDerniereImageAppuyee = 40;
	const float32 kDt = 1.f / 60.f;

	// ── L'etat d'une action : les trois champs du chapitre ─────────────────
	struct EtatAction {
		bool courant = false; // tenue (niveau)
		bool modifie = false; // a bascule depuis la synchronisation precedente
		bool actif = false;	  // une source materielle est liee
	};

	// Une synchronisation. modifie se calcule sur courant, pas sur la cle.
	void Synchroniser(EtatAction &a, bool lie, bool cleEnfoncee) {
		const bool avant = a.courant;
		a.actif = lie;
		a.courant = lie && cleEnfoncee; // une action inactive rend courant faux
		a.modifie = a.courant != avant;
	}

	// ── La main simulee : deux poses differentes ───────────────────────────
	NkMat4f PosePaume(int image) {
		const float32 f = (float32)image;
		const NkVec3f position = { 0.25f + 0.002f * f, 1.45f + 0.001f * f, 0.30f };
		return NkMat4f::Translate(position);
	}

	// La visee est calibree par le constructeur : devant la paume, un peu plus
	// bas. Ce n'est pas la meme pose.
	NkMat4f PoseVisee(const NkMat4f &paume) {
		return paume * NkMat4f::Translate({ 0.f, -0.03f, -0.10f });
	}

	NkVec3f Origine(const NkMat4f &pose) { return pose * NkVec3f{ 0.f, 0.f, 0.f }; }

	// ── Le dessin ───────────────────────────────────────────────────────────
	void Dessiner(NkRender3D *r3d, NkMeshSystem *meshes, NkMeshHandle mesh,
				  const NkVec3f &centre, const NkVec3f &taille, const NkVec3f &teinte) {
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
		(void)meshes;
	}

	void DessinerLaScene(NkRender3D *r3d, NkMeshSystem *meshes, const NkMat4f &objet,
						 const NkMat4f &paume, const NkMat4f &visee) {
		{ // le sol
			NkDrawCall3D dc;
			dc.mesh = meshes->GetPlane();
			dc.transform = NkMat4f::Scale({ 6.f, 1.f, 6.f });
			dc.aabb = { { -3.f, 0.f, -3.f }, { 3.f, 0.f, 3.f } };
			dc.castShadow = false;
			dc.tint = { 0.38f, 0.36f, 0.34f };
			dc.metallic = 0.f;
			dc.roughness = 1.f;
			r3d->Submit(dc);
		}

		const NkVec3f bois = { 0.55f, 0.38f, 0.22f };
		// la table : un plateau et quatre pieds
		Dessiner(r3d, meshes, meshes->GetCube(), { 0.30f, 0.725f, 0.20f },
				 { 1.20f, 0.05f, 0.80f }, bois);
		for (int i = 0; i < 4; ++i) {
			const float32 dx = ((i & 1) ? 1.f : -1.f) * 0.54f;
			const float32 dz = ((i & 2) ? 1.f : -1.f) * 0.34f;
			Dessiner(r3d, meshes, meshes->GetCube(), { 0.30f + dx, 0.35f, 0.20f + dz },
					 { 0.06f, 0.70f, 0.06f }, bois);
		}

		// la paume (bleue), la visee (orange) et le cube (rouge) ; le cube est
		// dessine avec sa pose complete, pas seulement sa position.
		Dessiner(r3d, meshes, meshes->GetSphere(), Origine(paume), { 0.10f, 0.10f, 0.10f },
				 { 0.25f, 0.45f, 0.90f });
		Dessiner(r3d, meshes, meshes->GetCube(), Origine(visee), { 0.04f, 0.04f, 0.04f },
				 { 0.95f, 0.55f, 0.10f });
		NkDrawCall3D dc;
		dc.mesh = meshes->GetCube();
		dc.transform = objet * NkMat4f::Scale({ 0.16f, 0.16f, 0.16f });
		const NkVec3f c = Origine(objet);
		dc.aabb = { { c.x - 0.1f, c.y - 0.1f, c.z - 0.1f }, { c.x + 0.1f, c.y + 0.1f, c.z + 0.1f } };
		dc.tint = { 0.85f, 0.15f, 0.12f };
		dc.metallic = 0.f;
		dc.roughness = 0.5f;
		r3d->Submit(dc);
	}

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const bool versionFront = Variable("SAISIE_VERSION", "niveau") == "front";
	const std::string dossier = Variable("SAISIE_SORTIE", ".");
	const std::string chemin = dossier + (versionFront ? "/front.png" : "/niveau.png");

	NkWindowConfig cfg;
	cfg.title = "Saisie d'un objet";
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
	od.name = "SaisieCible";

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

	// ── L'etat du geste ─────────────────────────────────────────────────────
	EtatAction saisir;
	NkMat4f objet = PosePaume(0) * NkMat4f::Translate({ 0.f, -0.02f, -0.07f });
	NkMat4f attache = NkMat4f::Identity(); // pose du cube dans le repere de la main
	bool tenu = false;
	bool suspendu = true; // pas de pesanteur tant que le cube n'a pas ete lache
	float32 vitesseY = 0.f;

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

		// 1. La main et la gachette de cette image.
		const NkMat4f paume = PosePaume(image);
		const NkMat4f visee = PoseVisee(paume);
		const bool gachette = image <= kDerniereImageAppuyee;
		Synchroniser(saisir, true, gachette);

		// 2. Le cube est-il assez pres de la paume pour etre saisi ?
		const NkVec3f p = Origine(paume);
		const NkVec3f o = Origine(objet);
		const float32 dx = p.x - o.x, dy = p.y - o.y, dz = p.z - o.z;
		const bool proche = std::sqrt(dx * dx + dy * dy + dz * dz) < 0.15f;

		// 3. Tenir, saisir, lacher.
		//
		//  La MAUVAISE version, ecrite d'abord. On ne tient que sur le front
		//  (changed) : l'objet est attache sur l'image de l'appui, et lache sur
		//  la suivante, des que changed retombe a faux :
		//
		//      if (saisir.courant && saisir.modifie && proche) {
		//          tenu = true;
		//          attache = paume.Inverse() * objet;
		//      } else {
		//          tenu = false;
		//      }
		//
		if (versionFront) {
			// Copie executable du commentaire ci-dessus, gardee pour produire
			// front.png.
			if (saisir.courant && saisir.modifie && proche) {
				tenu = true;
				attache = paume.Inverse() * objet;
			} else {
				tenu = false;
			}
		} else {
			// La BONNE version : on saisit sur le front de l'appui, on tient
			// tant que le niveau est vrai, on lache sur le front du relachement.
			// active est teste : une action inactive n'est pas un relachement.
			const bool appui = saisir.actif && saisir.courant && saisir.modifie;
			const bool relachement = saisir.actif && !saisir.courant && saisir.modifie;
			if (appui && proche) {
				tenu = true;
				// La pose du cube dans le repere de la main, figee une fois.
				attache = paume.Inverse() * objet;
			}
			if (relachement) {
				tenu = false;
			}
		}

		// 4. Mettre a jour le cube : suit la paume s'il est tenu, tombe sinon.
		if (tenu) {
			objet = paume * attache; // a chaque image
			suspendu = false;
		} else if (!suspendu) {
			vitesseY -= 9.81f * kDt;
			NkVec3f c = Origine(objet);
			c.y += vitesseY * kDt;
			const float32 repos = 0.75f + 0.08f; // dessus de la table + demi-cube
			if (c.y < repos) {
				c.y = repos;
				vitesseY = 0.f;
			}
			objet = NkMat4f::Translate(c);
		}
		if (tenu) {
			suspendu = false;
			vitesseY = 0.f;
		}

		// 5. Dessiner.
		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();

			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();

			NkCamera3DData cd;
			cd.position = { 1.7f, 1.5f, 2.3f };
			cd.target = { 0.35f, 1.10f, 0.20f };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 55.f;
			cd.aspect = (float32)devInit.width / (float32)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 100.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)image / 60.f;
			r3d->SetIBLStrength(0.35f);

			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.5f, -1.f, -0.35f };
			soleil.color = { 1.f, 0.96f, 0.88f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);
			DessinerLaScene(r3d, renderer->GetMeshSystem(), objet, paume, visee);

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

		// 6. La capture, au meme moment du geste dans les deux versions.
		if (image == kImageDeCapture) {
			const bool ok = cible->Capture(chemin.c_str());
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
