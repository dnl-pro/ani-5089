// =============================================================================
//  Chapitre 14, exo 10 : une source fixe, une tete qui tourne.
//
//  Le banc du chapitre 5 (moteur de son sur le dorsal NULL_OUTPUT, melange rendu a la
//  main avec RenderToBuffer, RMS de chaque oreille), refait avec UNE source immobile
//  et un auditeur dont on met a jour la POSITION ET L'ORIENTATION (avant ET haut) a
//  chaque bloc rendu, avec le DECALAGE DE MONDE du chapitre 17 ajoute a la position.
//
//  1. Panoramique : la source est fixe, a 1,50 m a droite du point de depart. La tete
//     fait un tour complet, de 0 a 315 degres par pas de 45. On ecrit, dans
//     panoramique.txt, une ligne par lacet : "lacet : 45, gauche : 104, droite : 528"
//     (les gains sont en milliemes : la RMS de l'oreille divisee par la RMS du meme son
//     rendu sans spatialisation, positional = faux, multipliee par 1000).
//  2. Occlusion : un mur (un pilier) s'interpose entre la source et l'auditeur. Trois
//     rayons paralleles (centre, haut, cote) vont de l'auditeur a la source ; chacun est
//     bloque ou non ; occlusion = bloques * 1000 / 3 ; volume = 1000 - occlusion. Les
//     lignes "position : 3, bloques : 2, occlusion : 666, volume : 334" vont dans
//     occlusion.txt. L'occlusion est aussi donnee au moteur (SetSourceOcclusion).
//  3. Capture : la scene avec le mur, vue de dessus, ecrite dans avant.png.
//
//  Il n'y a pas de casque : la tete suivie est simulee (1,70 m, position fixe).
//
//  Variables d'environnement (developpement seulement) :
//      DECALAGE_X, DECALAGE_Y, DECALAGE_Z   decalage de monde, en metres (0, 0, 1.5)
//      IMAGE_OUT   chemin complet du PNG ecrit (defaut avant.png)
// =============================================================================
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "NKPlatform/NkPlatformDetect.h"
#include "NKWindow/NKMain.h"
#include "NKWindow/Core/NkWindow.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKEvent/NkEventSystem.h"
#include "NKEvent/NkWindowEvent.h"
#include "NKAudio/NkAudio.h"

#include "NKRHI/Core/NkDeviceFactory.h"
#include "NKRenderer/NkRenderer.h"
#include "NKRenderer/Core/NkCamera.h"
#include "NKRenderer/Core/NkRenderGraph.h"
#include "NKRenderer/Core/NkTextureLibrary.h"
#include "NKRenderer/Mesh/NkMeshSystem.h"
#include "NKRenderer/Tools/Offscreen/NkOffscreenTarget.h"
#include "NKRenderer/Tools/Render2D/NkRender2D.h"
#include "NKRenderer/Tools/Render3D/NkRender3D.h"

using namespace nkentseu;
using namespace nkentseu::renderer;
using namespace nkentseu::audio;

static void ConfigureAppData(NkAppData &d) { d.appName = "Auditeur"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)

namespace {

	constexpr int FREQUENCE = 48000;
	constexpr int TAMPON = 256;
	constexpr int TRAMES = 48000; // une seconde de melange par mesure

	struct V3 { float x, y, z; };

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

	// ---- le monde (en metres) ----
	const V3 kTeteSuivie = { 0.f, 1.70f, 0.f };	 // la pose SUIVIE de la tete (simulee)
	const float kDistanceSource = 1.50f;			 // la source : 1,50 m a droite du depart
	// Le pilier (le mur) : une boite entre l'auditeur et la source, en coordonnees de monde,
	// relatives au point de depart (x : entre eux ; z : de -0,20 a +0,50 autour de l'axe).
	const float kMurX0 = 0.70f, kMurX1 = 0.80f;
	const float kMurZ0 = -0.20f, kMurZ1 = 0.50f;
	const float kMurHaut = 2.50f;
	const float kEcartRayon = 0.25f; // les rayons "haut" et "cote" sont decales de 25 cm

	// Rend TRAMES trames par blocs de TAMPON et donne la RMS de l'oreille gauche et de la droite.
	// A CHAQUE BLOC, l'auditeur recoit sa position ET son orientation (avant ET haut) : la
	// pose suivie plus le decalage de monde.
	void Mesurer(const V3 &tete, const V3 &decalage, const V3 &avant, const V3 &haut, float &rmsG, float &rmsD) {
		AudioEngine &moteur = AudioEngine::Instance();
		float bloc[TAMPON * 2];
		double sommeG = 0.0, sommeD = 0.0;
		int rendues = 0;
		while (rendues < TRAMES) {
			// >>> L'AUDITEUR : position (suivie + decalage de monde), puis orientation avant ET haut.
			moteur.SetListenerPosition(tete.x + decalage.x, tete.y + decalage.y, tete.z + decalage.z);
			moteur.SetListenerOrientation(avant.x, avant.y, avant.z, haut.x, haut.y, haut.z);
			// <<<
			int n = TRAMES - rendues;
			if (n > TAMPON) n = TAMPON;
			moteur.RenderToBuffer(bloc, n, 2);
			for (int i = 0; i < n; ++i) {
				sommeG += (double)bloc[2 * i] * (double)bloc[2 * i];
				sommeD += (double)bloc[2 * i + 1] * (double)bloc[2 * i + 1];
			}
			rendues += n;
		}
		rmsG = (float)std::sqrt(sommeG / TRAMES);
		rmsD = (float)std::sqrt(sommeD / TRAMES);
	}

	// Un segment coupe-t-il une boite (methode des plans paralleles) ?
	bool SegmentCoupeBoite(V3 a, V3 b, V3 mn, V3 mx) {
		const float A[3] = { a.x, a.y, a.z }, B[3] = { b.x, b.y, b.z };
		const float MN[3] = { mn.x, mn.y, mn.z }, MX[3] = { mx.x, mx.y, mx.z };
		float t0 = 0.f, t1 = 1.f;
		for (int i = 0; i < 3; ++i) {
			const float d = B[i] - A[i];
			if (std::fabs(d) < 1e-9f) {
				if (A[i] < MN[i] || A[i] > MX[i]) return false;
			} else {
				float ta = (MN[i] - A[i]) / d, tb = (MX[i] - A[i]) / d;
				if (ta > tb) { const float s = ta; ta = tb; tb = s; }
				if (ta > t0) t0 = ta;
				if (tb < t1) t1 = tb;
				if (t0 > t1) return false;
			}
		}
		return true;
	}

} // namespace

int nkmain(const NkEntryState &state) {
	(void)state;

	// Le decalage de monde (chapitre 17) : par defaut le point de depart de l'utilisateur,
	// a 1,5 m du mur du fond (comme au chapitre 13).
	const V3 decalage = { (float)std::atof(Variable("DECALAGE_X", "0").c_str()),
						  (float)std::atof(Variable("DECALAGE_Y", "0").c_str()),
						  (float)std::atof(Variable("DECALAGE_Z", "1.5").c_str()) };
	const std::string chemin = Variable("IMAGE_OUT", "avant.png");

	// La source, en coordonnees de MONDE : fixe, a 1,50 m a droite de la tete au depart.
	const V3 source = { kTeteSuivie.x + decalage.x + kDistanceSource, kTeteSuivie.y + decalage.y,
						kTeteSuivie.z + decalage.z };

	// ============================== LE SON ==============================
	AudioEngineConfig cfg;
	cfg.backend = AudioBackendType::NULL_OUTPUT; // aucune sortie sonore
	cfg.sampleRate = FREQUENCE;
	cfg.bufferSize = TAMPON;
	AudioEngine &moteur = AudioEngine::Instance();
	if (!moteur.Initialize(cfg)) {
		std::printf("Moteur de son indisponible\n");
		return 1;
	}
	AudioSample pluie = AudioGenerator::GenerateNoise(4.f, WaveformType::NOISE_PINK, FREQUENCE);

	const V3 haut = { 0.f, 1.f, 0.f };
	const V3 avantDepart = { 0.f, 0.f, -1.f };

	// La reference des gains : le meme bruit, sans spatialisation (positional = faux).
	float refG = 0.f, refD = 0.f;
	{
		VoiceParams p;
		p.looping = true;
		p.source3d.position[0] = source.x;
		p.source3d.position[1] = source.y;
		p.source3d.position[2] = source.z;
		p.source3d.positional = false;
		const AudioHandle voix = moteur.Play(pluie, p);
		Mesurer(kTeteSuivie, decalage, avantDepart, haut, refG, refD);
		moteur.Stop(voix);
	}
	const float reference = 0.5f * (refG + refD);
	std::printf("DIAG reference sans spatialisation : G %.4f D %.4f (reference %.4f)\n", (double)refG,
				(double)refD, (double)reference);

	// ---- 1. LE PANORAMIQUE : huit lacets, la source ne bouge pas ----
	std::FILE *fPan = std::fopen("panoramique.txt", "w");
	for (int lacet = 0; lacet < 360; lacet += 45) {
		const float a = (float)lacet * 3.14159265f / 180.f;
		// lacet positif = la tete tourne vers la gauche ; 0 degre regarde vers -Z.
		const V3 avant = { -std::sin(a), 0.f, -std::cos(a) };

		VoiceParams p;
		p.looping = true;
		p.source3d.position[0] = source.x;
		p.source3d.position[1] = source.y;
		p.source3d.position[2] = source.z;
		p.source3d.positional = true;
		const AudioHandle voix = moteur.Play(pluie, p);
		float g = 0.f, d = 0.f;
		Mesurer(kTeteSuivie, decalage, avant, haut, g, d);
		moteur.Stop(voix);

		const long gauche = std::lround((double)g / (double)reference * 1000.0);
		const long droite = std::lround((double)d / (double)reference * 1000.0);
		std::printf("lacet : %d, gauche : %ld, droite : %ld\n", lacet, gauche, droite);
		if (fPan) std::fprintf(fPan, "lacet : %d, gauche : %ld, droite : %ld\n", lacet, gauche, droite);
	}
	if (fPan) std::fclose(fPan);

	// ---- 2. L'OCCLUSION A TROIS RAYONS : le mur entre la source et l'auditeur ----
	const V3 mnMur = { decalage.x + kMurX0, decalage.y, decalage.z + kMurZ0 };
	const V3 mxMur = { decalage.x + kMurX1, decalage.y + kMurHaut, decalage.z + kMurZ1 };
	const float deplacements[9] = { -1.2f, -0.9f, -0.6f, -0.3f, 0.f, 0.3f, 0.6f, 0.9f, 1.2f };

	std::FILE *fOcc = std::fopen("occlusion.txt", "w");
	float rmsLibre = 0.f, rmsOcclus = 0.f;
	for (int k = 0; k < 9; ++k) {
		// L'auditeur se decale de deplacements[k] le long de z ; la source reste ou elle est.
		const V3 tete = { kTeteSuivie.x, kTeteSuivie.y, kTeteSuivie.z + deplacements[k] };
		const V3 oreille = { tete.x + decalage.x, tete.y + decalage.y, tete.z + decalage.z };

		// Trois rayons paralleles de l'oreille a la source : centre, haut (+25 cm en y),
		// cote (+25 cm en z).
		const V3 hautDec = { 0.f, kEcartRayon, 0.f };
		const V3 coteDec = { 0.f, 0.f, kEcartRayon };
		int bloques = 0;
		if (SegmentCoupeBoite(oreille, source, mnMur, mxMur)) ++bloques; // centre
		if (SegmentCoupeBoite({ oreille.x + hautDec.x, oreille.y + hautDec.y, oreille.z + hautDec.z },
							  { source.x + hautDec.x, source.y + hautDec.y, source.z + hautDec.z }, mnMur, mxMur))
			++bloques; // haut
		if (SegmentCoupeBoite({ oreille.x + coteDec.x, oreille.y + coteDec.y, oreille.z + coteDec.z },
							  { source.x + coteDec.x, source.y + coteDec.y, source.z + coteDec.z }, mnMur, mxMur))
			++bloques; // cote

		const int occlusion = bloques * 1000 / 3; // milliemes, division entiere
		const int volume = 1000 - occlusion;
		std::printf("position : %d, bloques : %d, occlusion : %d, volume : %d\n", k + 1, bloques, occlusion, volume);
		if (fOcc) std::fprintf(fOcc, "position : %d, bloques : %d, occlusion : %d, volume : %d\n", k + 1, bloques, occlusion, volume);

		// Pour le diagnostic : a la MEME position (donc a la meme distance), ce que le moteur
		// rend sans occlusion puis avec l'occlusion calculee. On ne le fait qu'une fois.
		if (bloques == 2 && rmsOcclus == 0.f) {
			for (int avecMur = 0; avecMur < 2; ++avecMur) {
				VoiceParams p;
				p.looping = true;
				p.source3d.position[0] = source.x;
				p.source3d.position[1] = source.y;
				p.source3d.position[2] = source.z;
				p.source3d.positional = true;
				const AudioHandle voix = moteur.Play(pluie, p);
				moteur.SetSourceOcclusion(voix, avecMur ? (float)occlusion / 1000.f : 0.f);
				float g = 0.f, d = 0.f;
				Mesurer(tete, decalage, avantDepart, haut, g, d);
				moteur.Stop(voix);
				if (avecMur) rmsOcclus = 0.5f * (g + d);
				else rmsLibre = 0.5f * (g + d);
			}
			std::printf("DIAG position %d, occlusion %d : le moteur rend %.4f avec le mur et %.4f sans (rapport %ld milliemes, volume seul : %d)\n",
						k + 1, occlusion, (double)rmsOcclus, (double)rmsLibre,
						std::lround((double)rmsOcclus / (double)rmsLibre * 1000.0), volume);
		}
	}
	if (fOcc) std::fclose(fOcc);
	moteur.Shutdown();
	AudioLoader::Free(pluie);

	// ============================== LA CAPTURE ==============================
	NkWindowConfig wcfg;
	wcfg.title = "Auditeur";
	wcfg.width = 1280;
	wcfg.height = 720;
	wcfg.centered = true;
	wcfg.vsync = false;
	NkWindow fenetre(wcfg);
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
	od.name = "AuditeurCible";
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

	const int nbImages = 30;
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

			// Vue de dessus et de cote : on voit l'auditeur, le mur et la source alignes.
			const V3 centreScene = { decalage.x + 0.75f, 1.0f, decalage.z };
			NkCamera3DData cd;
			cd.position = { centreScene.x, 3.6f, centreScene.z + 3.4f };
			cd.target = { centreScene.x, centreScene.y, centreScene.z };
			cd.up = { 0.f, 1.f, 0.f };
			cd.fovY = 60.f;
			cd.aspect = (float)devInit.width / (float)devInit.height;
			cd.nearPlane = 0.05f;
			cd.farPlane = 200.f;
			NkSceneContext sctx;
			sctx.camera = NkCamera3D(cd);
			sctx.time = (float)image / 60.f;
			r3d->SetIBLStrength(0.6f);
			NkLightDesc soleil;
			soleil.type = NkLightType::NK_DIRECTIONAL;
			soleil.direction = { -0.3f, -1.f, -0.4f };
			soleil.color = { 1.f, 0.97f, 0.9f };
			soleil.intensity = 3.f;
			soleil.castShadow = false;
			sctx.lights.PushBack(soleil);
			r3d->BeginScene(sctx);

			auto boite = [&](V3 centre, V3 taille, V3 couleur) {
				NkDrawCall3D dc;
				dc.mesh = renderer->GetMeshSystem()->GetCube();
				dc.transform = NkMat4f::Translate({ centre.x, centre.y, centre.z }) *
							   NkMat4f::Scale({ taille.x, taille.y, taille.z });
				dc.aabb = { { centre.x - taille.x * 0.5f, centre.y - taille.y * 0.5f, centre.z - taille.z * 0.5f },
							{ centre.x + taille.x * 0.5f, centre.y + taille.y * 0.5f, centre.z + taille.z * 0.5f } };
				dc.tint = { couleur.x, couleur.y, couleur.z };
				dc.metallic = 0.f;
				dc.roughness = 0.7f;
				r3d->Submit(dc);
			};

			NkDrawCall3D sol;
			sol.mesh = renderer->GetMeshSystem()->GetPlane();
			sol.transform = NkMat4f::Translate({ centreScene.x, 0.f, centreScene.z }) * NkMat4f::Scale({ 6.f, 1.f, 6.f });
			sol.aabb = { { centreScene.x - 6.f, -0.01f, centreScene.z - 6.f }, { centreScene.x + 6.f, 0.01f, centreScene.z + 6.f } };
			sol.tint = { 0.55f, 0.38f, 0.22f };
			sol.metallic = 0.f;
			sol.roughness = 0.8f;
			r3d->Submit(sol);

			// L'auditeur (bleu), la source (rouge), le mur (gris).
			const V3 oreille = { kTeteSuivie.x + decalage.x, kTeteSuivie.y + decalage.y, kTeteSuivie.z + decalage.z };
			boite(oreille, { 0.25f, 0.25f, 0.25f }, { 0.2f, 0.4f, 0.95f });
			boite(source, { 0.25f, 0.25f, 0.25f }, { 0.95f, 0.15f, 0.1f });
			boite({ (mnMur.x + mxMur.x) * 0.5f, (mnMur.y + mxMur.y) * 0.5f, (mnMur.z + mxMur.z) * 0.5f },
				  { mxMur.x - mnMur.x, mxMur.y - mnMur.y, mxMur.z - mnMur.z }, { 0.6f, 0.62f, 0.66f });

			// Les trois rayons de la position de depart : centre, haut, cote (petits cubes blancs).
			const V3 decs[3] = { { 0.f, 0.f, 0.f }, { 0.f, kEcartRayon, 0.f }, { 0.f, 0.f, kEcartRayon } };
			for (int r = 0; r < 3; ++r) {
				for (int s = 0; s <= 30; ++s) {
					const float t = (float)s / 30.f;
					boite({ oreille.x + (source.x - oreille.x) * t + decs[r].x,
							oreille.y + (source.y - oreille.y) * t + decs[r].y,
							oreille.z + (source.z - oreille.z) * t + decs[r].z },
						  { 0.02f, 0.02f, 0.02f }, { 1.f, 1.f, 0.9f });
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

	const bool ok = cible->Capture(chemin.c_str());
	std::printf("capture -> %s (%s)\n", chemin.c_str(), ok ? "ok" : "echec");

	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
