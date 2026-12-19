// =============================================================================
//  Chapitre 14, exo 9 : le menu qu'on porte au poignet.
//
//  Un menu ANCRE A LA MAIN GAUCHE, comme une montre :
//    - il est pose sur la pose de paume de la main gauche, un peu au-dessus, par
//      COMPOSITION de poses (Compose : une pose parente + un decalage dans SON repere) ;
//    - il n'apparait que si la paume est tournee vers le visage : un PRODUIT SCALAIRE
//      entre la normale de la paume et la direction du regard, compare a un seuil ;
//    - on le pointe avec la POSE DE VISEE de la main droite (pas la pose de paume) :
//      un rayon part de la visee, il est DESSINE, et il coupe le plan du menu.
//
//  Il n'y a pas de casque : les poses suivies sont simulees (position fixe, angle du
//  poignet par variable d'environnement) et la vibration est simulee par une ligne
//  dans la console (aucune manette n'est branchee). Le texte des boutons n'est pas
//  dessine : un bouton se reconnait a sa position et a sa couleur.
//
//  Convention des repères : la normale de la paume est l'axe "normale" de sa pose ;
//  quand la paume regarde le visage, la normale est OPPOSEE au regard, donc le
//  produit scalaire normale . regard est proche de -1 ; on teste son oppose.
//
//  Variables d'environnement (developpement seulement) :
//      POIGNET     angle du poignet en degres : 0 = paume tournee vers le visage,
//                  90 = poignet baisse, paume vers le bas (defaut 0)
//      SEUIL       seuil du produit scalaire en milliemes (defaut 700, environ 45 degres)
//      BOUTON      bouton vise par la main droite : 1, 2, 3, ou 0 pour aucun (defaut 2)
//      IMAGES      nombre d'images (defaut 30)
//      IMAGE_OUT   chemin complet du PNG ecrit a la derniere image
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

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "Menu"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

	struct V3 { float x, y, z; };
	V3 Add(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	V3 Sub(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
	V3 Mul(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
	float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	V3 Cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
	float Len(V3 a) { return std::sqrt(Dot(a, a)); }
	V3 Norm(V3 a) {
		const float l = Len(a);
		return (l > 1e-6f) ? Mul(a, 1.f / l) : V3{ 0.f, 0.f, 0.f };
	}
	NkVec3f Nk(V3 a) { return { a.x, a.y, a.z }; }

	// Une pose : une position et un repere (droite, doigts, normale).
	struct Pose {
		V3 pos;
		V3 droite;
		V3 doigts;
		V3 normale;
	};

	// COMPOSITION : l'enfant est decale de "o" DANS LE REPERE du parent.
	Pose Compose(const Pose &parent, V3 o) {
		Pose p = parent;
		p.pos = Add(parent.pos, Add(Mul(parent.droite, o.x), Add(Mul(parent.doigts, o.y), Mul(parent.normale, o.z))));
		return p;
	}

	// Les trois boutons du menu : 65 mm sur 50 mm, centres a x = -75, 0, +75 mm.
	const float kBoutonL = 0.065f;
	const float kBoutonH = 0.050f;
	const float kBoutonY = -0.025f;
	float BoutonX(int i) { return ((float)i - 1.f) * 0.075f; } // i = 0, 1, 2

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	const float poignet = (float)std::atof(Variable("POIGNET", "0").c_str()) * 3.14159265f / 180.f;
	const int seuilMilliemes = std::atoi(Variable("SEUIL", "700").c_str());
	const int boutonVise = std::atoi(Variable("BOUTON", "2").c_str()); // 1..3, 0 = aucun
	const int nbImages = std::max(1, std::atoi(Variable("IMAGES", "30").c_str()));
	const std::string chemin = Variable("IMAGE_OUT", "menu.png");

	NkWindowConfig cfg;
	cfg.title = "Menu";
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

	NkRendererConfig cfgEcran = NkRendererConfig::For2D(devInit.api, devInit.width, devInit.height);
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
	od.name = "MenuCible";

	NkOffscreenTarget *cible = rEcran->CreateOffscreen(od);
	if (cible == nullptr) {
		std::fprintf(stderr, "cible hors ecran refusee\n");
		NkRenderer::Destroy(rEcran);
		NkDeviceFactory::Destroy(device);
		return 1;
	}

	NkRendererConfig cfgScene = NkRendererConfig::ForGame(devInit.api, devInit.width, devInit.height);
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
	renderer->SetFinalColorTarget(rEcran->GetTextures()->GetRHIHandle(cible->GetColorResult()));
	renderer->SetRenderSizeOverride(devInit.width, devInit.height);

	// ---- les poses SUIVIES (simulees) ----
	// Tete a 1,60 m, regard incline de 25 degres vers le bas (on regarde sa main).
	const V3 oeil = { 0.f, 1.60f, 0.f };
	const float tangage = -25.f * 3.14159265f / 180.f;
	const V3 regard = { 0.f, std::sin(tangage), -std::cos(tangage) };

	// Main gauche : la pose de PAUME. Sa normale part de la position de la paume vers le
	// visage (poignet = 0), puis bascule vers le bas quand on baisse le poignet.
	const V3 paumePos = { -0.12f, 1.20f, -0.40f };
	const V3 versVisage = Norm(Sub(oeil, paumePos));
	const V3 bas = { 0.f, -1.f, 0.f };
	Pose paume;
	paume.pos = paumePos;
	paume.normale = Norm(Add(Mul(versVisage, std::cos(poignet)), Mul(bas, std::sin(poignet))));
	V3 doigts = Sub(V3{ 0.f, 1.f, 0.f }, Mul(paume.normale, paume.normale.y)); // le haut du monde, projete
	if (Len(doigts) < 0.2f) {
		doigts = Sub(regard, Mul(paume.normale, Dot(regard, paume.normale))); // poignet a plat : le regard
	}
	paume.doigts = Norm(doigts);
	paume.droite = Norm(Cross(paume.doigts, paume.normale));

	// >>> LE PRODUIT SCALAIRE : normale de la paume . regard. Paume tournee vers le visage =
	// normale opposee au regard, donc on teste l'oppose du produit scalaire.
	const float tourneeVersVisage = -Dot(paume.normale, regard);
	const int milliemes = (int)std::lround(tourneeVersVisage * 1000.f);
	const bool menuVisible = (milliemes >= seuilMilliemes);
	// <<<

	// >>> LA COMPOSITION : le menu est une pose enfant de la paume, 10 cm au-dessus
	// (le long de la normale) et 3 cm vers les doigts.
	const Pose poseMenu = Compose(paume, { 0.f, 0.03f, 0.10f });
	// <<<

	// Main droite : sa pose de PAUME (poignee) n'est PAS utilisee pour pointer. Le rayon part de
	// sa POSE DE VISEE : position un peu en avant de la main, direction vers le point vise.
	const V3 poigneeDroite = { 0.20f, 1.15f, -0.45f };
	V3 centreBouton = { 0.f, 0.f, 0.f };
	V3 dirVisee = { 0.f, 0.f, -1.f };
	if (boutonVise >= 1 && boutonVise <= 3) {
		centreBouton = Add(poseMenu.pos, Add(Mul(poseMenu.droite, BoutonX(boutonVise - 1)),
											 Add(Mul(poseMenu.doigts, kBoutonY), Mul(poseMenu.normale, 0.005f))));
		dirVisee = Norm(Sub(centreBouton, poigneeDroite));
	}
	const V3 originVisee = Add(poigneeDroite, Mul(dirVisee, 0.05f)); // pose de visee : origine
	// la direction de la pose de visee est dirVisee.

	// Le rayon coupe le plan du menu : coordonnees locales du point touche.
	float tTouche = -1.f;
	float lx = 0.f, ly = 0.f;
	const float denom = Dot(dirVisee, poseMenu.normale);
	if (menuVisible && std::fabs(denom) > 1e-4f) {
		const float t = Dot(Sub(poseMenu.pos, originVisee), poseMenu.normale) / denom;
		if (t > 0.f) {
			tTouche = t;
			const V3 p = Add(originVisee, Mul(dirVisee, t));
			lx = Dot(Sub(p, poseMenu.pos), poseMenu.droite);
			ly = Dot(Sub(p, poseMenu.pos), poseMenu.doigts);
		}
	}
	int survol = 0; // 1..3, 0 = aucun
	if (tTouche > 0.f) {
		for (int i = 0; i < 3; ++i) {
			if (std::fabs(lx - BoutonX(i)) <= kBoutonL * 0.5f && std::fabs(ly - kBoutonY) <= kBoutonH * 0.5f) {
				survol = i + 1;
			}
		}
	}

	int image = 0;
	bool tourne = true;
	while (tourne && fenetre.IsOpen() && image < nbImages) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
		}
		if (!tourne) break;
		++image;

		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();
			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();

			NkCamera3DData cd;
			cd.position = Nk(oeil);
			cd.target = Nk(Add(oeil, regard));
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 90.f;
			cd.aspect = (float)devInit.width / (float)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 200.f;

			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float)image / 60.f;
			r3d->SetIBLStrength(0.6f);

			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.3f, -0.6f, -0.5f };
			soleil.color = { 1.f, 0.97f, 0.9f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);

			auto cube = [&](V3 centre, float t, V3 couleur) {
				const NkVec3f c = Nk(centre);
				NkDrawCall3D dc;
				dc.mesh = renderer->GetMeshSystem()->GetCube();
				dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale({ t, t, t });
				dc.aabb = { { c.x - t * 0.5f, c.y - t * 0.5f, c.z - t * 0.5f },
							{ c.x + t * 0.5f, c.y + t * 0.5f, c.z + t * 0.5f } };
				dc.tint = Nk(couleur);
				dc.metallic = 0.f;
				dc.roughness = 0.6f;
				r3d->Submit(dc);
			};

			// Le monde : un sol et un mur du fond, pour situer la scene.
			NkDrawCall3D sol;
			sol.mesh = renderer->GetMeshSystem()->GetPlane();
			sol.transform = NkMat4f::Translate({ 0.f, 0.f, 0.f }) * NkMat4f::Scale({ 6.f, 1.f, 8.f });
			sol.aabb = { { -3.f, -0.01f, -4.f }, { 3.f, 0.01f, 4.f } };
			sol.tint = { 0.55f, 0.38f, 0.22f };
			sol.metallic = 0.f;
			sol.roughness = 0.8f;
			r3d->Submit(sol);
			{
				const NkVec3f c = { 0.f, 1.25f, -3.05f };
				NkDrawCall3D mur;
				mur.mesh = renderer->GetMeshSystem()->GetCube();
				mur.transform = NkMat4f::Translate(c) * NkMat4f::Scale({ 6.2f, 2.5f, 0.1f });
				mur.aabb = { { c.x - 3.1f, c.y - 1.25f, c.z - 0.05f }, { c.x + 3.1f, c.y + 1.25f, c.z + 0.05f } };
				mur.tint = { 0.85f, 0.82f, 0.75f };
				mur.metallic = 0.f;
				mur.roughness = 0.7f;
				r3d->Submit(mur);
			}

			// Les deux mains : un cube rouge (gauche, paume) et un cube vert (droite).
			cube(paume.pos, 0.09f, { 0.9f, 0.2f, 0.2f });
			cube(poigneeDroite, 0.09f, { 0.2f, 0.8f, 0.2f });

			if (menuVisible) {
				// Le menu : une plaque de cases de 1 cm dans le plan (droite, doigts), puis les
				// boutons en relief. Chaque case est un petit cube pose a sa place 3D.
				const float cote = 0.01f;
				const float taille = 0.0125f; // un peu plus grand que le pas : pas de trou
				for (int ix = -12; ix < 12; ++ix) {
					for (int iy = -8; iy < 8; ++iy) {
						const V3 p = Add(poseMenu.pos, Add(Mul(poseMenu.droite, ((float)ix + 0.5f) * cote),
														   Mul(poseMenu.doigts, ((float)iy + 0.5f) * cote)));
						cube(p, taille, { 0.08f, 0.09f, 0.14f });
					}
				}
				for (int i = 0; i < 3; ++i) {
					const bool survole = (survol == i + 1);
					const V3 couleur = survole ? V3{ 1.f, 0.85f, 0.1f } : V3{ 0.2f, 0.45f, 0.95f };
					const int nx = (int)std::lround(kBoutonL / cote);
					const int ny = (int)std::lround(kBoutonH / cote);
					for (int ix = 0; ix < nx; ++ix) {
						for (int iy = 0; iy < ny; ++iy) {
							const float px = BoutonX(i) + ((float)ix + 0.5f - (float)nx * 0.5f) * cote;
							const float py = kBoutonY + ((float)iy + 0.5f - (float)ny * 0.5f) * cote;
							const V3 p = Add(poseMenu.pos, Add(Mul(poseMenu.droite, px),
															   Add(Mul(poseMenu.doigts, py), Mul(poseMenu.normale, 0.006f))));
							cube(p, taille, couleur);
						}
					}
				}

				// LE RAYON, DESSINE : de l'origine de la pose de visee jusqu'au menu (ou 1 m).
				const float longueur = (tTouche > 0.f) ? tTouche : 1.0f;
				const int nb = std::max(1, (int)(longueur / 0.02f));
				const V3 couleurRayon = (survol != 0) ? V3{ 0.2f, 1.f, 0.3f } : V3{ 1.f, 1.f, 1.f };
				for (int k = 0; k <= nb; ++k) {
					cube(Add(originVisee, Mul(dirVisee, longueur * (float)k / (float)nb)), 0.006f, couleurRayon);
				}
			}

			if (auto *graph = renderer->GetRenderGraph()) {
				graph->Execute(cmd);
			}
			if (auto *r2d = rEcran->GetRender2D()) {
				r2d->DrawImage(cible->GetColorResult(), { 0.f, 0.f, (float)devInit.width, (float)devInit.height });
			}
			rEcran->Present();
			rEcran->EndFrame();
		}
	}

	// Le compte rendu : ce que le programme a decide.
	std::printf("poignet : %.0f degres, produit scalaire (oppose) : %d milliemes, seuil : %d, menu : %s\n",
				poignet * 180.f / 3.14159265f, milliemes, seuilMilliemes, menuVisible ? "visible" : "range");
	if (menuVisible) {
		// Taille minimale d'un bouton : trois fois l'angle d'une cible d'ecran (50 centiemes de degre).
		const long long distanceMm = (long long)std::lround(Len(Sub(poseMenu.pos, oeil)) * 1000.f);
		const long long largeurMin = 3 * 50 * distanceMm / 5700;
		std::printf("bouton : %d mm de large, minimum %lld mm a %lld mm de l'oeil\n",
					(int)std::lround(kBoutonL * 1000.f), largeurMin, distanceMm);
		std::printf("rayon : pose de visee de la main droite, bouton survole : %d\n", survol);
		if (survol != 0) {
			std::printf("vibration simulee : 20 ms sur la manette droite (bouton %d)\n", survol);
		}
	}
	const bool ok = cible->Capture(chemin.c_str());
	std::printf("capture -> %s (%s)\n", chemin.c_str(), ok ? "ok" : "echec");

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
