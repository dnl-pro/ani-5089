// =============================================================================
//  Exo 10 : la manette qui s'eteint pendant qu'on tient un objet.
//
//  Meme main simulee et meme cube que l'exo 9 : le cube est fixe a la pose de
//  la PAUME, en suspension dans la main au depart. Le geste dure vingt images :
//      - la gachette est enfoncee pendant TOUTES les vingt images ;
//      - la manette s'eteint de l'image 6 a l'image 15 (dix images) : actif
//        est force a faux, puis remis a vrai a l'image 16.
//
//  Une action inactive rend courant faux, exactement comme un bouton relache.
//  Les deux versions voient donc la meme chose ; elles n'en font pas la meme
//  chose :
//      avant  -> on lache des que courant est faux, sans tester actif :
//                le cube tombe a l'image 6, alors que le joueur tient toujours
//                la gachette ;
//      apres  -> on ne lache que si actif est vrai ET si c'est un vrai front
//                de relachement : le cube reste tenu.
//
//  Variables d'environnement :
//      ACTIF_VERSION  avant | apres (apres par defaut)
//      ACTIF_SORTIE   dossier ou ecrire journal.txt et la capture (le dossier
//                     courant par defaut)
//  Les deux versions ecrivent le meme journal.txt : les trois champs, image par
//  image, pendant vingt images. La capture est prise a l'image 15, la derniere
//  image ou la manette est eteinte, pour les deux versions.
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

static void ConfigureAppData(NkAppData &d) { d.appName = "ManetteEteinte"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	const int kImageDeCapture = 15; // la meme pour les deux versions
	const int kImageFinale = 20;
	const int kPremiereImageEteinte = 6;
	const int kDerniereImageEteinte = 15; // dix images eteintes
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

	const bool versionAvant = Variable("ACTIF_VERSION", "apres") == "avant";
	const std::string dossier = Variable("ACTIF_SORTIE", ".");
	const std::string chemin = dossier + (versionAvant ? "/avant.png" : "/apres.png");
	std::FILE *journal = std::fopen((dossier + "/journal.txt").c_str(), "w");
	if (journal == nullptr) {
		std::fprintf(stderr, "impossible d'ecrire journal.txt\n");
		return 1;
	}

	NkWindowConfig cfg;
	cfg.title = "Manette eteinte";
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
	od.name = "ActifCible";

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
	bool actifAvant = true;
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
		const bool gachette = true; // le doigt reste sur la gachette
		const bool manetteAllumee =
			!(image >= kPremiereImageEteinte && image <= kDerniereImageEteinte);
		Synchroniser(saisir, manetteAllumee, gachette);

		// Le journal : les trois champs, sur chaque image.
		std::fprintf(journal, "image : %d, courant : %d, change : %d, actif : %d\n", image,
					 saisir.courant ? 1 : 0, saisir.modifie ? 1 : 0, saisir.actif ? 1 : 0);
		std::fflush(journal);

		// 2. Le cube est-il assez pres de la paume pour etre saisi ?
		const NkVec3f p = Origine(paume);
		const NkVec3f o = Origine(objet);
		const float32 dx = p.x - o.x, dy = p.y - o.y, dz = p.z - o.z;
		const bool proche = std::sqrt(dx * dx + dy * dy + dz * dz) < 0.12f;

		// 3. Tenir, saisir, lacher.
		//
		//  La version AVANT : on tient sur le niveau, mais sans tester actif.
		//  Des que courant est faux, on lache. Or une manette eteinte rend
		//  courant faux, exactement comme un doigt qui se leve :
		//
		//      if (saisir.courant && saisir.modifie && proche) {
		//          tenu = true;
		//          attache = paume.Inverse() * objet;
		//      }
		//      if (!saisir.courant) {
		//          tenu = false;
		//      }
		//
		if (versionAvant) {
			// Copie executable du commentaire ci-dessus, gardee pour produire
			// avant.png.
			if (saisir.courant && saisir.modifie && proche) {
				tenu = true;
				attache = paume.Inverse() * objet;
			}
			if (!saisir.courant) {
				tenu = false;
			}
		} else {
			// La version APRES : on ne lache que si actif est vrai ET si c'est
			// un vrai front de relachement. Pendant que la manette est eteinte,
			// on ne decide rien : on garde l'objet.
			//
			// Choix assume : tenir l'objet pendant la coupure. Une manette qui
			// s'eteint toute seule n'est pas un joueur qui lache. Contrepartie :
			// si le joueur relache la gachette pendant la coupure, aucun front
			// n'est vu ; on le rattrape a la reprise (actif repasse a vrai avec
			// courant faux), pas avant.
			const bool reprise = saisir.actif && !actifAvant;
			const bool appui = saisir.actif && saisir.courant && saisir.modifie;
			const bool relachement =
				saisir.actif && !saisir.courant && (saisir.modifie || reprise);
			if (appui && proche) {
				tenu = true;
				attache = paume.Inverse() * objet;
			}
			if (relachement) {
				tenu = false;
			}
		}
		actifAvant = saisir.actif;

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

	std::fclose(journal);
	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
