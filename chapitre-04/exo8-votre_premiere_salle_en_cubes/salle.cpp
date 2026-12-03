// =============================================================================
//  Chapitre 4, exo 8 : votre premiere salle en cubes.
//
//  La salle fait 4 m x 4 m et 2.5 m de haut, l'origine est au centre du sol
//  (y = 0 est le dessus du sol). Le sol est un plan (GetPlane) ; les quatre
//  murs et le plafond sont des cubes (GetCube, de -0.5 a +0.5) mis a l'echelle.
//
//  Chaque piece est posee avec une matrice  Translate(centre) * Scale(taille) :
//  la mise a l'echelle s'applique d'abord (autour de l'origine du cube), puis
//  la translation deplace le resultat. Dans l'autre ordre, la salle serait
//  demesuree. Un mur de hauteur h a son centre en y = h / 2 : sans cela, la
//  moitie du mur serait enterree sous le sol.
//
//  Les murs sont a l'interieur de l'emprise 4 m x 4 m (epaisseur 0.1 m).
//
//  Sous-systemes du renderer, nommes un par un : le dessin 3D et la cible hors
//  ecran sont allumes, le 2D, le texte, la surimpression et les ombres sont
//  eteints (la salle n'a besoin de rien d'autre).
//
//  Variable d'environnement (developpement seulement) :
//      SALLE_SORTIE  chemin complet du PNG a ecrire (salle.png par defaut)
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

static void ConfigureAppData(NkAppData &d) { d.appName = "Salle"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	const int kImageDeCapture = 8;
	const int kImages = 10;

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const std::string chemin = Variable("SALLE_SORTIE", "salle.png");

	NkWindowConfig cfg;
	cfg.title = "Salle";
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
	od.name = "SalleCible";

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

	// Le nom lisible de l'interface graphique, a copier dans backend.txt.
	std::printf("interface : %s\n", NkGraphicsApiName(devInit.api));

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

			// La camera : dans un coin de la salle, qui regarde le coin oppose.
			NkCamera3DData cd;
			cd.position = { 1.5f, 1.60f, 1.5f };
			cd.target = { -1.f, 1.00f, -1.f };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 80.f;
			cd.aspect = (float32)devInit.width / (float32)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 200.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float32)image / 60.f;
			r3d->SetIBLStrength(0.6f);

			// Le soleil : une lumiere directionnelle.
			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.4f, -1.f, -0.3f };
			soleil.color = { 1.f, 0.95f, 0.85f };
			soleil.intensity = 3.f;
			soleil.castShadow = false; // pas de sous-systeme d'ombres
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);

			// >>> SALLE
			// Une piece de la salle : maille mise a l'echelle puis deplacee.
			// Matrice = Translate(centre) * Scale(taille) : echelle d'abord.
			auto piece = [&](NkMeshHandle maille, NkVec3f centre, NkVec3f taille, NkVec3f couleur,
							 float32 epaisseurAabb) {
				NkDrawCall3D dc;
				dc.mesh = maille;
				dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale(taille);
				dc.aabb = { { centre.x - taille.x * 0.5f, centre.y - epaisseurAabb,
							  centre.z - taille.z * 0.5f },
							{ centre.x + taille.x * 0.5f, centre.y + epaisseurAabb,
							  centre.z + taille.z * 0.5f } };
				dc.tint = couleur;
				dc.metallic = 0.f;
				dc.roughness = 0.7f;
				r3d->Submit(dc);
			};
			// Pour un cube, la demi-hauteur de la boite englobante est taille.y / 2.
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

			const float32 largeur = 4.f;	// x
			const float32 profondeur = 4.f; // z
			const float32 hauteur = 2.5f;	// y
			const float32 e = 0.1f;			// epaisseur des murs et du plafond

			const NkVec3f couleurSol = { 0.55f, 0.38f, 0.22f };
			const NkVec3f couleurMur = { 0.85f, 0.82f, 0.75f };
			const NkVec3f couleurPlafond = { 0.92f, 0.92f, 0.92f };

			// Le sol : un plan 1 m x 1 m (dans XZ) mis a l'echelle 4 x 4, au niveau y = 0.
			piece(renderer->GetMeshSystem()->GetPlane(), { 0.f, 0.f, 0.f },
				  { largeur, 1.f, profondeur }, couleurSol, 0.01f);

			// Les quatre murs : cubes de hauteur 2.5, centres en y = hauteur / 2
			// (poses SUR le sol, pas enterres), a l'interieur de l'emprise 4 x 4.
			const float32 yMur = hauteur * 0.5f;
			cube({ 0.f, yMur, -(profondeur * 0.5f - e * 0.5f) }, { largeur, hauteur, e }, couleurMur); // fond
			cube({ 0.f, yMur, (profondeur * 0.5f - e * 0.5f) }, { largeur, hauteur, e }, couleurMur);	// devant
			cube({ -(largeur * 0.5f - e * 0.5f), yMur, 0.f }, { e, hauteur, profondeur }, couleurMur); // gauche
			cube({ (largeur * 0.5f - e * 0.5f), yMur, 0.f }, { e, hauteur, profondeur }, couleurMur);	// droite

			// Le plafond : cube plat dont le dessus est a 2.5 m.
			cube({ 0.f, hauteur - e * 0.5f, 0.f }, { largeur, e, profondeur }, couleurPlafond);
			// <<< SALLE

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
