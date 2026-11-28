// =============================================================================
//  Exo 9 : le champ qui decide.
//
//  Le choix du backend est UN champ du descripteur de session :
//      SessionDesc::backend  (Simulateur ou Casque)
//  Ce champ n'est lu qu'a UN seul endroit : le test dans CreerBackend(), dans
//  la fabrique. Tout le reste du fichier (la boucle, la scene, la capture) est
//  le code metier : il ne regarde jamais ce champ, il parle seulement a
//  l'interface IBackend. La boucle est identique sur les deux backends.
//
//  Ce que fait la fabrique avec Casque :
//      1. elle cherche un runtime OpenXR : la variable XR_RUNTIME_JSON, puis la
//         bibliotheque openxr_loader dans le PATH ;
//      2. meme si elle en trouve un, ce kit n'a PAS de module XR : aucune
//         session ne peut etre creee ici. Le backend casque n'est donc pas
//         implemente, et la fabrique le dit au lieu de faire semblant.
//      3. repli : elle detruit ce qu'elle avait cree (rien), journalise la
//         raison, et rend le simulateur. Le programme ne refuse jamais de
//         demarrer.
//
//  Variable d'environnement (pour le developpement seulement) :
//      FABRIQUE_SORTIE  chemin complet du PNG a ecrire (capture.png par defaut)
//  Elle n'a aucun lien avec le choix du backend.
//
//  Pour changer de backend, on change UNE ligne : celle qui porte le marqueur
//  CHAMP_BACKEND dans ConfigurerLaSession().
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
#include <filesystem>
#include <memory>
#include <string>
#include <thread>

using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "ChampQuiDecide"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	// =========================================================================
	//  LE DESCRIPTEUR DE SESSION
	// =========================================================================
	enum class Backend { Simulateur, Casque };

	struct SessionDesc {
		Backend backend = Backend::Simulateur; // le champ qui decide
		int trames = 20;
		int trameDeCapture = 20;
	};

	// La seule ligne qui change d'un backend a l'autre.
	SessionDesc ConfigurerLaSession() {
		SessionDesc d;
		d.backend = Backend::Simulateur; // CHAMP_BACKEND
		return d;
	}

	// =========================================================================
	//  L'INTERFACE QUE VOIT LE CODE METIER
	// =========================================================================
	class IBackend {
	public:
		virtual ~IBackend() {}
		virtual const char *Nom() const = 0;
		// Lacet de la tete, en degres, a la trame donnee.
		virtual float32 LacetDeLaTete(int trame) = 0;
	};

	// Le simulateur : une tete scriptee qui tourne de 1.5 degre par trame.
	class BackendSimulateur : public IBackend {
	public:
		const char *Nom() const override { return "simulateur"; }
		float32 LacetDeLaTete(int trame) override { return 1.5f * (float32)trame; }
	};

	// =========================================================================
	//  LA FABRIQUE : le seul endroit qui lit SessionDesc::backend
	// =========================================================================
	struct ResultatFabrique {
		std::unique_ptr<IBackend> backend;
		bool repli = false;
		std::string demande; // le backend demande, pour le journal
		std::string raison;	 // pourquoi le repli, s'il y en a un
	};

	bool ExisteDansLePath(const char *fichier) {
		const char *path = std::getenv("PATH");
		if (path == nullptr) return false;
#if defined(_WIN32)
		const char separateur = ';';
#else
		const char separateur = ':';
#endif
		const std::string tout(path);
		std::size_t debut = 0;
		while (debut <= tout.size()) {
			std::size_t fin = tout.find(separateur, debut);
			if (fin == std::string::npos) fin = tout.size();
			const std::string dossier = tout.substr(debut, fin - debut);
			if (!dossier.empty()) {
				std::error_code ec;
				if (std::filesystem::exists(std::filesystem::path(dossier) / fichier, ec)) {
					return true;
				}
			}
			debut = fin + 1;
		}
		return false;
	}

	// Tente de creer le backend casque. Rend nullptr et la raison si elle echoue.
	std::unique_ptr<IBackend> TenterCasque(std::string &raison) {
		bool runtimeTrouve = false;
		std::string source;

		const char *json = std::getenv("XR_RUNTIME_JSON");
		std::error_code ec;
		if (json != nullptr && *json != '\0' && std::filesystem::exists(json, ec)) {
			runtimeTrouve = true;
			source = "variable XR_RUNTIME_JSON";
		} else {
#if defined(_WIN32)
			const char *loader = "openxr_loader.dll";
#else
			const char *loader = "libopenxr_loader.so.1";
#endif
			if (ExisteDansLePath(loader)) {
				runtimeTrouve = true;
				source = std::string(loader) + " dans le PATH";
			}
		}

		if (!runtimeTrouve) {
			raison = "aucun runtime OpenXR trouve (ni XR_RUNTIME_JSON, ni openxr_loader dans le PATH)";
			return nullptr;
		}
		// Ce kit n'a pas de module XR : on ne peut pas creer de session.
		raison = "runtime trouve (" + source +
				 ") mais ce kit n'a pas de module XR : aucune session ne peut etre creee";
		return nullptr;
	}

	ResultatFabrique CreerBackend(const SessionDesc &desc) {
		ResultatFabrique r;
		// LE SEUL TEST DU PROGRAMME QUI LIT LE CHAMP DE BACKEND.
		if (desc.backend == Backend::Casque) {
			r.demande = "casque";
			r.backend = TenterCasque(r.raison);
			if (r.backend == nullptr) {
				// Le repli : rien n'a ete cree, donc rien a detruire. On repart
				// sur le simulateur, et on le dit.
				r.repli = true;
				r.backend = std::unique_ptr<IBackend>(new BackendSimulateur());
			}
		} else {
			r.demande = "simulateur";
			r.backend = std::unique_ptr<IBackend>(new BackendSimulateur());
		}
		return r;
	}

	// =========================================================================
	//  LE CODE METIER : ne regarde jamais le champ de backend
	// =========================================================================
	const float32 kPi = 3.14159265f;

	NkVec3f Direction(float32 lacetDegres) {
		const float32 r = lacetDegres * kPi / 180.f;
		return { std::sin(r), 0.f, -std::cos(r) };
	}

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

	void DessinerLaScene(NkRender3D *r3d, NkMeshSystem *meshes, const NkVec3f &tete,
						 float32 lacet) {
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

		// les piliers, fixes dans le monde
		for (int i = -2; i <= 6; ++i) {
			const NkVec3f d = Direction(15.f * (float32)i);
			const NkVec3f c = { tete.x + d.x * 4.f, 1.25f, tete.z + d.z * 4.f };
			const float32 k = (float32)(i + 2) / 8.f;
			Dessiner(r3d, meshes->GetCube(), c, { 0.30f, 2.50f, 0.30f },
					 { 0.30f + 0.40f * k, 0.45f, 0.85f - 0.45f * k });
		}

		// la croix verte, accrochee a la camera
		const NkVec3f d = Direction(lacet);
		const NkVec3f c = { tete.x + d.x * 2.5f, tete.y, tete.z + d.z * 2.5f };
		Dessiner(r3d, meshes->GetCube(), c, { 0.02f, 0.60f, 0.02f }, { 0.10f, 0.95f, 0.20f });
		Dessiner(r3d, meshes->GetCube(), c, { 0.60f, 0.02f, 0.02f }, { 0.10f, 0.95f, 0.20f });
	}

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	// ---- Le descripteur, puis la fabrique : c'est tout ce qui parle de backend.
	const SessionDesc desc = ConfigurerLaSession();
	ResultatFabrique fabrique = CreerBackend(desc);
	IBackend *backend = fabrique.backend.get();
	std::printf("backend demande : %s\n", fabrique.demande.c_str());
	if (fabrique.repli) {
		std::printf("REPLI : %s\n", fabrique.raison.c_str());
	}
	std::printf("backend retenu : %s\n", backend->Nom());

	const std::string chemin = Variable("FABRIQUE_SORTIE", "capture.png");

	NkWindowConfig cfg;
	cfg.title = "Le champ qui decide";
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
	od.name = "FabriqueCible";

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

	int trame = 0;
	bool tourne = true;

	// ---- La boucle : identique sur les deux backends.
	while (tourne && fenetre.IsOpen() && trame < desc.trames) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) {
				tourne = false;
			}
		}
		if (!tourne) break;

		++trame;
		const float32 lacet = backend->LacetDeLaTete(trame);

		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();

			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();

			const NkVec3f avant = Direction(lacet);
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
			sctx.time = (float32)trame / 72.f;
			r3d->SetIBLStrength(0.35f);

			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.5f, -1.f, -0.35f };
			soleil.color = { 1.f, 0.96f, 0.88f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);

			r3d->BeginScene(sctx);
			DessinerLaScene(r3d, renderer->GetMeshSystem(), positionTete, lacet);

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

		if (trame == desc.trameDeCapture) {
			const bool ok = cible->Capture(chemin.c_str());
			std::printf("capture trame %d -> %s (%s)\n", trame, chemin.c_str(),
						ok ? "ok" : "echec");
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(40));
	}

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
