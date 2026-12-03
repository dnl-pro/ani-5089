// =============================================================================
//  Chapitre 4, exo 27 : cent cubes et le premier mur du reel.
//
//  La piece de l'exo 25 (sol, trois murs, table, deux cubes, soleil de depart)
//  est remplie de cubes identiques disposes en grille au-dessus de la table.
//  Deux manieres de les dessiner :
//
//      un_par_un : un r3d->Submit(NkDrawCall3D) par cube -> un appel de tirage
//                  par cube ;
//      groupe    : UN SEUL r3d->SubmitInstanced(NkDrawCallInstanced) pour tous
//                  les cubes (un tableau de transformations + un tableau de
//                  teintes). Sa boite englobante (aabb) doit CONTENIR tous les
//                  cubes : sinon le rendu ecarte tout le lot d'un coup.
//
//  Pour chaque nombre de cubes de la liste, on mesure sur 400 trames (apres 20
//  trames de chargement non comptees) la frequence d'image et le compteur
//  drawCalls de renderer->GetStats(), imprimes dans la console. On cherche le
//  premier nombre sous le seuil, puis on l'affine par 3 dichotomies.
//
//  Seuil : 60 images/s, sauf si la piece seule (0 cube) est deja sous 60 :
//  alors la moitie de sa frequence de depart (ou SEUIL_FPS, si donne).
//
//  Variables d'environnement (developpement seulement) :
//      CUBES_MODE   un_par_un (defaut) | groupe
//      COMPTES      liste de nombres de cubes, ex. 0,100,200,400,800,1600
//      SEUIL_FPS    seuil impose (pour reprendre celui du premier mode)
//      CUBES_IMAGE  chemin d'un PNG ecrit apres chaque etape (controle visuel)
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

static void ConfigureAppData(NkAppData &d) { d.appName = "CentCubes"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	const int kEchauffement = 20; // trames de chargement, non comptees
	const int kMesure = 400;	  // trames mesurees par etape
	const int kCouches = 10;	  // la grille a 10 couches de hauteur

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

	std::vector<int> Liste(const std::string &texte) {
		std::vector<int> v;
		std::string cur;
		for (size_t i = 0; i <= texte.size(); ++i) {
			if (i == texte.size() || texte[i] == ',') {
				if (!cur.empty()) v.push_back(std::atoi(cur.c_str()));
				cur.clear();
			} else {
				cur.push_back(texte[i]);
			}
		}
		return v;
	}

	// Position, taille et teinte du cube i dans la grille de n cubes.
	struct CubeGrille {
		NkVec3f centre;
		float32 cote;
		NkVec3f teinte;
	};

	CubeGrille Cube(int i, int n) {
		const int parCouche = (n + kCouches - 1) / kCouches;
		const int nx = (int)std::ceil(std::sqrt((double)parCouche));
		const float32 pas = std::fmin(0.06f, 2.4f / (float32)nx);
		const int ix = i % nx;
		const int iz = (i / nx) % nx;
		const int iy = i / (nx * nx);
		CubeGrille c;
		c.centre = { ((float32)ix - (float32)(nx - 1) * 0.5f) * pas, 1.2f + (float32)iy * pas,
					 -1.5f + ((float32)iz - (float32)(nx - 1) * 0.5f) * pas };
		c.cote = pas * 0.5f;
		c.teinte = { 0.3f + 0.7f * (float32)ix / (float32)nx,
					 0.3f + 0.7f * (float32)iy / (float32)kCouches,
					 0.3f + 0.7f * (float32)iz / (float32)nx };
		return c;
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const std::string mode = Variable("CUBES_MODE", "un_par_un");
	if (mode != "un_par_un" && mode != "groupe") {
		std::fprintf(stderr, "CUBES_MODE inconnu : %s (un_par_un, groupe)\n", mode.c_str());
		return 1;
	}
	const bool groupe = (mode == "groupe");
	const std::string imageSortie = Variable("CUBES_IMAGE", "");
	std::vector<int> comptes = Liste(Variable("COMPTES", "0,100,200,400,800,1600,3200,6400"));
	if (comptes.empty() || comptes[0] != 0) comptes.insert(comptes.begin(), 0);

	NkWindowConfig cfg;
	cfg.title = "Cent cubes";
	cfg.width = 1280;
	cfg.height = 720;
	cfg.centered = true;
	cfg.vsync = false; // avec la synchro verticale, la cadence plafonne a celle de l'ecran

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
	od.name = "CubesCible";

	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		std::fprintf(stderr, "cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	// Le renderer de la scene : meme configuration que l'exo 25 (3D + ombres).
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
	renderer->SetFinalColorTarget(
		rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
	renderer->SetRenderSizeOverride(devInit.width, devInit.height);

	bool tourne = true;

	// Mesure une etape : n cubes, kEchauffement + kMesure trames. Renvoie la
	// frequence d'image sur les kMesure trames et le drawCalls de la derniere.
	unsigned dcRenderer = 0, dcEcran = 0; // les deux compteurs du renderer (voir plus bas)
	auto etape = [&](int n, double &fps, unsigned &drawCalls) {
		std::printf("DEBUT mode=%s cubes=%d\n", mode.c_str(), n);
		std::fflush(stdout);
		double totalMs = 0.0;
		fps = 0.0;
		drawCalls = 0;
		for (int image = 1; image <= kEchauffement + kMesure && tourne; ++image) {
			NkEvent *ev = nullptr;
			while (NkEvents().PollEvent(ev)) {
				if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
			}
			if (!tourne || !fenetre.IsOpen()) {
				tourne = false;
				break;
			}
			const auto debut = std::chrono::steady_clock::now();

			if (rEcran->BeginFrame()) {
				NkICommandBuffer *cmd = rEcran->GetCmd();
				NkRender3D *r3d = renderer->GetRender3D();

				renderer->FlushGraphRebuilds();
				r3d->ResetFrame();

				// La camera : la meme que l'exo 25, immobile.
				NkCamera3DData cd;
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

				NkLightDesc soleil;
				soleil.type = NkLightType::NK_DIRECTIONAL;
				soleil.direction = { -0.4f, -1.f, -0.3f };
				soleil.color = { 1.f, 0.95f, 0.85f };
				soleil.intensity = 3.f;
				soleil.castShadow = true;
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

				// >>> CUBES
				if (n > 0) {
					if (!groupe) {
						// Maniere 1 : un Submit par cube = un appel de tirage par cube.
						for (int i = 0; i < n; ++i) {
							const CubeGrille c = Cube(i, n);
							NkDrawCall3D dc;
							dc.mesh = renderer->GetMeshSystem()->GetCube();
							dc.transform = NkMat4f::Translate(c.centre) *
										   NkMat4f::Scale({ c.cote, c.cote, c.cote });
							dc.aabb = { { c.centre.x - c.cote * 0.5f, c.centre.y - c.cote * 0.5f,
										  c.centre.z - c.cote * 0.5f },
										{ c.centre.x + c.cote * 0.5f, c.centre.y + c.cote * 0.5f,
										  c.centre.z + c.cote * 0.5f } };
							dc.castShadow = false;
							dc.tint = c.teinte;
							dc.metallic = 0.f;
							dc.roughness = 0.6f;
							r3d->Submit(dc);
						}
					} else {
						// Maniere 2 : UN SEUL SubmitInstanced pour tous les cubes.
						NkDrawCallInstanced di;
						di.mesh = renderer->GetMeshSystem()->GetCube();
						NkVec3f mn = { 1e30f, 1e30f, 1e30f };
						NkVec3f mx = { -1e30f, -1e30f, -1e30f };
						for (int i = 0; i < n; ++i) {
							const CubeGrille c = Cube(i, n);
							di.transforms.PushBack(NkMat4f::Translate(c.centre) *
												   NkMat4f::Scale({ c.cote, c.cote, c.cote }));
							di.tints.PushBack(c.teinte);
							const float32 h = c.cote * 0.5f;
							mn = { std::fmin(mn.x, c.centre.x - h), std::fmin(mn.y, c.centre.y - h),
								   std::fmin(mn.z, c.centre.z - h) };
							mx = { std::fmax(mx.x, c.centre.x + h), std::fmax(mx.y, c.centre.y + h),
								   std::fmax(mx.z, c.centre.z + h) };
						}
						// La boite doit contenir TOUS les cubes, sinon le lot entier
						// est ecarte d'un coup par le rendu.
						di.aabb = { mn, mx };
						r3d->SubmitInstanced(di);
					}
				}
				// <<< CUBES

				if (auto *graph = renderer->GetRenderGraph()) {
					graph->Execute(cmd);
				}
				// Trois lectures du meme compteur : le tampon de commandes (compte
				// chaque appel de tirage emis), puis les deux renderers (leurs
				// stats ne se remplissent qu'a leur propre EndFrame).
				drawCalls = (unsigned)cmd->Stats().drawCalls;
				dcRenderer = (unsigned)renderer->GetStats().drawCalls;
				if (auto *r2d = rEcran->GetRender2D()) {
					r2d->DrawImage(cible->GetColorResult(),
								   { 0.f, 0.f, (float32)devInit.width, (float32)devInit.height });
				}
				rEcran->Present();
				rEcran->EndFrame();
				dcEcran = (unsigned)rEcran->GetStats().drawCalls;
			}

			const auto fin = std::chrono::steady_clock::now();
			if (image > kEchauffement) {
				totalMs += std::chrono::duration<double, std::milli>(fin - debut).count();
			}
			if (image == kEchauffement + kMesure && !imageSortie.empty()) {
				cible->Capture(imageSortie.c_str());
			}
			// Un compteur courant, pour voir passer la mesure.
			if (image % 100 == 0) {
				std::printf("  ... %s, %d cubes, image %d : drawCalls %u\n", mode.c_str(), n, image,
							drawCalls);
				std::fflush(stdout);
			}
		}
		fps = (totalMs > 0.0) ? 1000.0 * (double)kMesure / totalMs : 0.0;
	};

	auto mesure = [&](int n, double &fps, unsigned &drawCalls) {
		etape(n, fps, drawCalls);
		std::printf("MESURE mode=%s cubes=%d fps=%.2f drawCalls=%u (tampon de commandes ; "
					"renderer->GetStats()=%u, ecran->GetStats()=%u) sur %d trames\n",
					mode.c_str(), n, fps, drawCalls, dcRenderer, dcEcran, kMesure);
		std::fflush(stdout);
	};

	// 0 cube : la piece seule, qui fixe le seuil.
	double fps0 = 0.0;
	unsigned dc0 = 0;
	mesure(0, fps0, dc0);
	double seuil = (fps0 < 60.0) ? fps0 / 2.0 : 60.0;
	const std::string impose = Variable("SEUIL_FPS", "");
	if (!impose.empty()) seuil = std::atof(impose.c_str());
	std::printf("SEUIL_FPS %.2f (%s)\n", seuil,
				!impose.empty() ? "impose" : (fps0 < 60.0 ? "moitie de la piece seule" : "60"));

	int bas = 0, haut = -1;
	double fpsHaut = 0.0;
	unsigned dcHaut = 0;
	for (size_t k = 1; k < comptes.size() && tourne && haut < 0; ++k) {
		double f = 0.0;
		unsigned d = 0;
		mesure(comptes[k], f, d);
		if (f < seuil) {
			haut = comptes[k];
			fpsHaut = f;
			dcHaut = d;
		} else {
			bas = comptes[k];
		}
	}
	if (haut >= 0) {
		for (int it = 0; it < 3 && tourne && haut - bas > 1; ++it) {
			const int milieu = (bas + haut) / 2;
			double f = 0.0;
			unsigned d = 0;
			mesure(milieu, f, d);
			if (f < seuil) {
				haut = milieu;
				fpsHaut = f;
				dcHaut = d;
			} else {
				bas = milieu;
			}
		}
		std::printf("RESULT mode=%s : sous le seuil (%.2f) des %d cubes : fps=%.2f drawCalls=%u ; "
					"encore au-dessus avec %d cubes\n",
					mode.c_str(), seuil, haut, fpsHaut, dcHaut, bas);
	} else {
		std::printf("RESULT mode=%s : seuil (%.2f) non atteint jusqu'a %d cubes\n", mode.c_str(),
					seuil, bas);
	}

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
