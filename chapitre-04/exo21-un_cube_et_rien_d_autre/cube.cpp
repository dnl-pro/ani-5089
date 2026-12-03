// =============================================================================
//  Chapitre 4, exo 21 : un cube, et rien d'autre.
//
//  Un seul cube blanc, deux metres devant la camera, eclaire par un soleil.
//  Le cube vient du systeme de mailles (GetCube(), de -0.5 a +0.5 sur chaque
//  axe) et il est soumis au rendu 3D avec une boite englobante en coordonnees
//  du MONDE : le rendu decide ce qui est en vue a partir de cette boite, pas du
//  maillage.
//
//  La liste des causes d'un ecran vide, dans l'ordre ou on la parcourt :
//      1. pas de lumiere ;
//      2. la camera est dans le cube, ou regarde ailleurs ;
//      3. une echelle de zero ;
//      4. NK_SS_RENDER3D eteint ;
//      5. la boite englobante (aabb) laissee non reglee.
//
//  Variable d'environnement (developpement seulement) :
//      CUBE_SORTIE  chemin complet du PNG a ecrire (cube.png par defaut)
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

static void ConfigureAppData(NkAppData &d) { d.appName = "UnCube"; }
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

	const std::string chemin = Variable("CUBE_SORTIE", "cube.png");

	NkWindowConfig cfg;
	cfg.title = "Un cube";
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
	od.name = "CubeCible";

	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		std::fprintf(stderr, "cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	// Puis le renderer de la scene, avec ses sous-systemes nommes : le dessin
	// de mailles en 3D (NK_SS_RENDER3D) suffit ici.
	NkRendererConfig cfgScene =
		NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
	cfgScene.Enable(NK_SS_RENDER3D);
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

			// La camera : debout pres de l'entree.
			NkCamera3DData cd;
			cd.position = { 0.f, 1.70f, 1.5f };
			cd.target = { 0.f, 1.40f, -2.f };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 70.f;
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
			soleil.direction = { -0.4f, -1.f, -0.3f };
			soleil.color = { 1.f, 0.95f, 0.85f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);

			// >>> CUBE
			const NkVec3f avant = { cd.target.x - cd.position.x, cd.target.y - cd.position.y,
									cd.target.z - cd.position.z };
			const float32 longueur =
				std::sqrt(avant.x * avant.x + avant.y * avant.y + avant.z * avant.z);
			// deux metres devant la camera, le long de son axe de visee
			const NkVec3f centre = { cd.position.x + avant.x / longueur * 2.0f,
									 cd.position.y + avant.y / longueur * 2.0f,
									 cd.position.z + avant.z / longueur * 2.0f };
			const float32 cote = 1.0f;
			NkDrawCall3D dc;
			dc.mesh = renderer->GetMeshSystem()->GetCube();
			dc.transform = NkMat4f::Translate(centre) * NkMat4f::Scale({ cote, cote, cote });
			dc.aabb = { { centre.x - cote * 0.5f, centre.y - cote * 0.5f, centre.z - cote * 0.5f }, { centre.x + cote * 0.5f, centre.y + cote * 0.5f, centre.z + cote * 0.5f } };
			dc.tint = { 1.f, 1.f, 1.f };
			dc.metallic = 0.f;
			dc.roughness = 0.5f;
			r3d->Submit(dc);
			// <<< CUBE

			if (image == kImageDeCapture) {
				const float32 dx = centre.x - cd.position.x;
				const float32 dy = centre.y - cd.position.y;
				const float32 dz = centre.z - cd.position.z;
				std::printf("distance camera-cube : %.3f m\n",
							(double)std::sqrt(dx * dx + dy * dy + dz * dz));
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
