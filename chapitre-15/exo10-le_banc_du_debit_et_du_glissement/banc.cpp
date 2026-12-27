// =============================================================================
//  Chapitre 15, exo 10 : le banc du debit et du glissement.
//
//  Trois modes, choisis par la variable MODE :
//
//    MODE=debit          envoie de VRAIS paquets de 92 octets en UDP (boucle locale) pour
//                        cinq configurations, compte les octets rendus par sendto, et
//                        ecrit une ligne par configuration :
//                          personnes : 8, cadence : 20, octets : 92, debit : 14720
//    MODE=interpolation  interpole entre les positions recues (images entre deux paquets,
//                        positions en millimetres) et ecrit une ligne par image :
//                          image : 3, fraction : 750, position : 750
//    MODE=extrapolation  montre l'extrapolation, BORNEE A 100 ms, quand plus rien n'arrive
//    (sans MODE)         la salle a deux personnes de l'exo 9, avec interpolation du
//                        participant distant, et une capture possible.
//
//  Variables d'environnement de la salle (mode par defaut) :
//      NOM, PLACE, PORT, SANS_FILTRE, SECONDE_CAPTURE, IMAGE_OUT   comme a l'exo 9
//      INTERPOLATION   1 (defaut) = le participant distant glisse ; 0 = il saute, a chaque
//                      paquet recu
//      TRACE           1 = dessine la trace de la main droite du participant distant (les
//                      positions affichees des 24 dernieres images) : un saut y fait un trou
//      GESTE           rapide = ma main droite balaie large, pour que le saut se voie
//  Variables des autres modes :
//      IMAGES          images entre deux paquets, mode interpolation (defaut 4)
//      POSITIONS       positions recues en millimetres, separees par des virgules
//                      (defaut 0,1000,400,900)
// =============================================================================
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#endif

#ifndef SANS_MOTEUR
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
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#ifndef SANS_MOTEUR
using namespace nkentseu;
using namespace nkentseu::renderer;

static void ConfigureAppData(NkAppData &d) { d.appName = "Banc"; }
NK_REGISTER_ENTRY_APPDATA_UPDATER(ConfigureAppData)
#endif

namespace {

	std::string Variable(const char *nom, const char *defaut) {
		const char *t = std::getenv(nom);
		return (t != nullptr && *t != '\0') ? std::string(t) : std::string(defaut);
	}

	long long MaintenantMs() {
		using namespace std::chrono;
		return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
	}
	long long HorlogeMs() { // horloge murale : la meme sur les deux programmes
		using namespace std::chrono;
		return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
	}

	// ----------------------------------------------------------------- maths
	struct V3 { float x, y, z; };
	V3 Add(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	V3 Mul(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }

	struct Quater { float x, y, z, w; };
	Quater Produit(Quater a, Quater b) {
		return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
				 a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
				 a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
				 a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
	}
	Quater DepuisLacetTangage(float lacet, float tangage) {
		const Quater qy = { 0.f, std::sin(lacet * 0.5f), 0.f, std::cos(lacet * 0.5f) };
		const Quater qx = { std::sin(tangage * 0.5f), 0.f, 0.f, std::cos(tangage * 0.5f) };
		return Produit(qy, qx);
	}
	V3 Tourne(Quater q, V3 v) { // v + 2 w (u x v) + 2 u x (u x v), u = partie vectorielle
		const V3 u = { q.x, q.y, q.z };
		const V3 uv = { u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x };
		const V3 uuv = { u.y * uv.z - u.z * uv.y, u.z * uv.x - u.x * uv.z, u.x * uv.y - u.y * uv.x };
		return Add(v, Add(Mul(uv, 2.f * q.w), Mul(uuv, 2.f)));
	}

	// ------------------------------------------------------- poses et paquet
	struct PoseReseau { float pos[3]; float quat[4]; }; // 28 octets
	struct PaquetPose {
		std::uint32_t id;
		std::uint32_t trame;
		PoseReseau tete, gauche, droite;
	};
	static_assert(sizeof(PaquetPose) == 92, "un paquet doit faire 92 octets");

	PoseReseau Fabrique(V3 p, Quater q) {
		PoseReseau r;
		r.pos[0] = p.x; r.pos[1] = p.y; r.pos[2] = p.z;
		r.quat[0] = q.x; r.quat[1] = q.y; r.quat[2] = q.z; r.quat[3] = q.w;
		return r;
	}
	V3 Position(const PoseReseau &p) { return { p.pos[0], p.pos[1], p.pos[2] }; }
	Quater Orientation(const PoseReseau &p) { return { p.quat[0], p.quat[1], p.quat[2], p.quat[3] }; }

	std::uint32_t IdDepuisNom(const std::string &nom) { // FNV-1a
		std::uint32_t h = 2166136261u;
		for (unsigned char c : nom) { h ^= c; h *= 16777619u; }
		return h;
	}

	// Ma personne, simulee : je regarde l'autre place, ma tete balance, mes mains bougent.
	PaquetPose MaPose(std::uint32_t id, std::uint32_t trame, int place, long long ms) {
		const float t = (float)(ms % 600000) / 1000.f;
		const float pi = 3.14159265f;
		const V3 base = (place == 0) ? V3{ -0.8f, 1.6f, 0.3f } : V3{ 0.8f, 1.6f, -0.7f };
		const float lacetBase = (place == 0) ? -58.f * pi / 180.f : 122.f * pi / 180.f;
		const float lacet = lacetBase + 20.f * pi / 180.f * std::sin(2.f * pi * t / 6.f);
		const float tangage = 6.f * pi / 180.f * std::sin(2.f * pi * t / 4.f);
		const Quater qTete = DepuisLacetTangage(lacet, tangage);
		const V3 tete = Add(base, { 0.f, 0.03f * std::sin(2.f * pi * t / 3.f), 0.f });

		const Quater qCorps = DepuisLacetTangage(lacet, 0.f);
		const V3 gauche = Add(tete, Tourne(qCorps, { -0.28f, -0.38f + 0.12f * std::sin(2.f * pi * t / 3.f), -0.35f }));
		const bool rapide = Variable("GESTE", "") == "rapide";
		const float balayage = rapide ? 0.55f * std::sin(2.f * pi * t / 1.5f) : 0.f; // 2 m/s environ
		const V3 droite = Add(tete, Tourne(qCorps, { 0.28f + balayage, -0.38f + 0.12f * std::cos(2.f * pi * t / 3.f), -0.35f }));
		const Quater qGauche = DepuisLacetTangage(lacet, 25.f * pi / 180.f * std::sin(2.f * pi * t / 3.f));
		const Quater qDroite = DepuisLacetTangage(lacet, -25.f * pi / 180.f * std::cos(2.f * pi * t / 3.f));

		PaquetPose p;
		p.id = id;
		p.trame = trame;
		p.tete = Fabrique(tete, qTete);
		p.gauche = Fabrique(gauche, qGauche);
		p.droite = Fabrique(droite, qDroite);
		return p;
	}

	// ------------------------------------------------------------------ reseau
	// UDP en diffusion, socket NON BLOQUANT. Sous Windows, ws2_32.dll est chargee a
	// l'execution : aucune option de liaison supplementaire n'est necessaire.
#ifdef _WIN32
	typedef UINT_PTR Sock;
	const Sock SOCK_INVALIDE = ~(Sock)0;
	struct AdrIn { std::uint16_t famille; std::uint16_t port; std::uint32_t adresse; char zero[8]; };
	typedef int (__stdcall *FWSAStartup)(WORD, void *);
	typedef Sock (__stdcall *FSocket)(int, int, int);
	typedef int (__stdcall *FSetSockOpt)(Sock, int, int, const char *, int);
	typedef int (__stdcall *FBind)(Sock, const void *, int);
	typedef int (__stdcall *FIoctl)(Sock, long, unsigned long *);
	typedef int (__stdcall *FSendTo)(Sock, const char *, int, int, const void *, int);
	typedef int (__stdcall *FRecvFrom)(Sock, char *, int, int, void *, int *);
	typedef int (__stdcall *FClose)(Sock);
	struct ApiReseau {
		FSocket socket; FSetSockOpt setsockopt; FBind bind; FIoctl ioctlsocket;
		FSendTo sendto; FRecvFrom recvfrom; FClose closesocket;
	} api;

	bool ReseauInit() {
		HMODULE dll = LoadLibraryA("ws2_32.dll");
		if (dll == nullptr) return false;
		FWSAStartup demarre = (FWSAStartup)(void *)GetProcAddress(dll, "WSAStartup");
		api.socket = (FSocket)(void *)GetProcAddress(dll, "socket");
		api.setsockopt = (FSetSockOpt)(void *)GetProcAddress(dll, "setsockopt");
		api.bind = (FBind)(void *)GetProcAddress(dll, "bind");
		api.ioctlsocket = (FIoctl)(void *)GetProcAddress(dll, "ioctlsocket");
		api.sendto = (FSendTo)(void *)GetProcAddress(dll, "sendto");
		api.recvfrom = (FRecvFrom)(void *)GetProcAddress(dll, "recvfrom");
		api.closesocket = (FClose)(void *)GetProcAddress(dll, "closesocket");
		if (!demarre || !api.socket || !api.setsockopt || !api.bind || !api.ioctlsocket ||
			!api.sendto || !api.recvfrom || !api.closesocket) return false;
		char donnees[512];
		return demarre(MAKEWORD(2, 2), donnees) == 0;
	}
	std::uint16_t Reseau16(int v) { return (std::uint16_t)(((v & 0xFF) << 8) | ((v >> 8) & 0xFF)); }

	Sock OuvreEcoute(int port) {
		Sock s = api.socket(2 /*AF_INET*/, 2 /*SOCK_DGRAM*/, 17 /*UDP*/);
		if (s == SOCK_INVALIDE) return s;
		int oui = 1;
		api.setsockopt(s, 0xffff, 0x0004 /*SO_REUSEADDR*/, (const char *)&oui, sizeof(oui));
		api.setsockopt(s, 0xffff, 0x0020 /*SO_BROADCAST*/, (const char *)&oui, sizeof(oui));
		AdrIn a = { 2, Reseau16(port), 0, {0} };
		if (api.bind(s, &a, sizeof(a)) != 0) return SOCK_INVALIDE;
		unsigned long un = 1;
		if (api.ioctlsocket(s, (long)0x8004667E /*FIONBIO*/, &un) != 0) return SOCK_INVALIDE; // non bloquant
		return s;
	}
	void Diffuse(Sock s, const void *octets, int n, int port) {
		AdrIn a = { 2, Reseau16(port), 0xFFFFFFFFu, {0} };
		api.sendto(s, (const char *)octets, n, 0, &a, sizeof(a));
	}
	int Recoit(Sock s, void *tampon, int max) {
		AdrIn de; int taille = sizeof(de);
		return api.recvfrom(s, (char *)tampon, max, 0, &de, &taille);
	}
	int EnvoieLocal(Sock s, const void *octets, int n, int port) { // vers 127.0.0.1
		AdrIn a = { 2, Reseau16(port), 0x0100007Fu, {0} };
		return api.sendto(s, (const char *)octets, n, 0, &a, sizeof(a));
	}
	void Ferme(Sock s) { api.closesocket(s); }
#else
	typedef int Sock;
	const Sock SOCK_INVALIDE = -1;
	bool ReseauInit() { return true; }
	Sock OuvreEcoute(int port) {
		Sock s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
		if (s < 0) return SOCK_INVALIDE;
		int oui = 1;
		setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &oui, sizeof(oui));
#ifdef SO_REUSEPORT
		setsockopt(s, SOL_SOCKET, SO_REUSEPORT, &oui, sizeof(oui));
#endif
		setsockopt(s, SOL_SOCKET, SO_BROADCAST, &oui, sizeof(oui));
		sockaddr_in a;
		std::memset(&a, 0, sizeof(a));
		a.sin_family = AF_INET;
		a.sin_port = htons((unsigned short)port);
		a.sin_addr.s_addr = htonl(INADDR_ANY);
		if (bind(s, (const sockaddr *)&a, sizeof(a)) != 0) return SOCK_INVALIDE;
		fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK); // non bloquant
		return s;
	}
	void Diffuse(Sock s, const void *octets, int n, int port) {
		sockaddr_in a;
		std::memset(&a, 0, sizeof(a));
		a.sin_family = AF_INET;
		a.sin_port = htons((unsigned short)port);
		a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
		sendto(s, octets, (size_t)n, 0, (const sockaddr *)&a, sizeof(a));
	}
	int Recoit(Sock s, void *tampon, int max) {
		return (int)recvfrom(s, tampon, (size_t)max, 0, nullptr, nullptr);
	}
	int EnvoieLocal(Sock s, const void *octets, int n, int port) { // vers 127.0.0.1
		sockaddr_in a;
		std::memset(&a, 0, sizeof(a));
		a.sin_family = AF_INET;
		a.sin_port = htons((unsigned short)port);
		a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		return (int)sendto(s, octets, (size_t)n, 0, (const sockaddr *)&a, sizeof(a));
	}
	void Ferme(Sock s) { close(s); }
#endif

	// ------------------------------------------------------- l'etat partage
	struct Distante {
		PaquetPose dernier;
		long long recuA = 0;
		PaquetPose avant;       // le paquet precedent : de quoi interpoler
		long long avantA = 0;
		bool aAvant = false;
	};

	// Position affichee a l'instant "maintenant", entre le paquet precedent (p1, recu a t1) et
	// le dernier (p2, recu a t2). Les positions sont ici des flottants en metres ; la meme
	// regle s'ecrit en entiers dans le mode interpolation.
	//   - pendant l'intervalle qui suit le dernier paquet : interpolation de p1 vers p2 ;
	//   - passe cet intervalle, plus rien n'est arrive : EXTRAPOLATION a la vitesse mesuree,
	//     mais pas plus de BORNE_EXTRAPOLATION_MS, puis la position reste figee.
	const long long BORNE_EXTRAPOLATION_MS = 100;

	V3 PositionAffichee(V3 p1, long long t1, V3 p2, long long t2, long long maintenant, bool interpole) {
		if (!interpole) return p2; // sans interpolation : on affiche le dernier paquet tel quel
		const long long dt = t2 - t1;
		if (dt <= 0 || dt > 500) return p2; // pas de paquet precedent utilisable
		const float f = (float)(maintenant - t2) / (float)dt;
		if (f <= 1.f) {
			return Add(p1, Mul(Add(p2, Mul(p1, -1.f)), f));
		}
		const V3 vitesse = Mul(Add(p2, Mul(p1, -1.f)), 1.f / (float)dt); // metres par ms
		const long long depasse = std::min(maintenant - (t2 + dt), BORNE_EXTRAPOLATION_MS);
		return Add(p2, Mul(vitesse, (float)depasse));
	}

	// Le paquet a afficher : les trois positions interpolees, l'orientation du dernier paquet.
	PaquetPose Affichee(const Distante &d, long long maintenant, bool interpole) {
		PaquetPose r = d.dernier;
		if (!d.aAvant) return r;
		PoseReseau PaquetPose::*membres[3] = { &PaquetPose::tete, &PaquetPose::gauche, &PaquetPose::droite };
		for (PoseReseau PaquetPose::*m : membres) {
			const V3 p = PositionAffichee(Position(d.avant.*m), d.avantA, Position(d.dernier.*m), d.recuA, maintenant, interpole);
			(r.*m).pos[0] = p.x; (r.*m).pos[1] = p.y; (r.*m).pos[2] = p.z;
		}
		return r;
	}

	struct PetitCube { V3 centre; float taille; V3 couleur; };

	const V3 kPalette[] = {
		{ 0.90f, 0.20f, 0.20f }, { 0.20f, 0.50f, 0.95f }, { 0.20f, 0.80f, 0.30f },
		{ 0.95f, 0.75f, 0.10f }, { 0.80f, 0.30f, 0.90f }, { 0.10f, 0.80f, 0.80f },
	};

	// Une boite de nx x ny x nz petits cubes, posee dans le repere de la pose recue
	// (x = droite, y = haut, z = vers l'arriere : l'avant est -z).
	void BoiteVoxels(std::vector<PetitCube> &sortie, const PoseReseau &pose, int nx, int ny, int nz, float pas, V3 couleur) {
		const V3 p = Position(pose);
		const Quater q = Orientation(pose);
		for (int ix = 0; ix < nx; ++ix) {
			for (int iy = 0; iy < ny; ++iy) {
				for (int iz = 0; iz < nz; ++iz) {
					const V3 local = { ((float)ix - (float)(nx - 1) * 0.5f) * pas,
									   ((float)iy - (float)(ny - 1) * 0.5f) * pas,
									   ((float)iz - (float)(nz - 1) * 0.5f) * pas };
					sortie.push_back({ Add(p, Tourne(q, local)), pas * 1.12f, couleur });
				}
			}
		}
	}

	// Un participant distant : TROIS formes (tete aplatie, deux mains allongees) et un
	// repere blanc sur la face avant de la tete.
	void DessineParticipant(std::vector<PetitCube> &sortie, const PaquetPose &p, V3 couleur) {
		const float pas = 0.025f;
		BoiteVoxels(sortie, p.tete, 8, 7, 3, pas, couleur); // 20 cm x 17,5 cm x 7,5 cm : aplatie
		// Repere : un bloc blanc 2 x 2 colle sur la face avant (z negatif) de la tete.
		const V3 pt = Position(p.tete);
		const Quater qt = Orientation(p.tete);
		for (int ix = 0; ix < 2; ++ix) {
			for (int iy = 0; iy < 2; ++iy) {
				const V3 local = { ((float)ix - 0.5f) * pas, ((float)iy - 0.5f) * pas, -2.f * pas };
				sortie.push_back({ Add(pt, Tourne(qt, local)), pas * 1.12f, { 1.f, 1.f, 1.f } });
			}
		}
		const V3 main = Mul(couleur, 0.75f);
		BoiteVoxels(sortie, p.gauche, 2, 2, 7, pas, main); // 5 cm x 5 cm x 17,5 cm : allongee
		BoiteVoxels(sortie, p.droite, 2, 2, 7, pas, main);
	}

	struct SceneVue {
		V3 oeil, avant, haut;
		std::vector<PetitCube> cubes;
		int distants = 0;
	};

} // namespace

// Tout ce qui n'est pas le dessin : lit le reseau, filtre, met a jour, construit la scene.
struct SessionJeu {
	std::string nom;
	std::uint32_t monId = 0;
	int place = 0;
	int port = 7777;
	bool sansFiltre = false;
	Sock sock = SOCK_INVALIDE;
	std::uint32_t maTrame = 0;
	long long dernierEnvoi = 0;
	long long debut = 0;

	std::map<std::uint32_t, Distante> distants;
	std::map<std::uint32_t, std::uint32_t> derniereTrame; // par expediteur : dernier numero applique
	long long recus = 0, miens = 0, jetes = 0;

	bool Demarre() {
		nom = Variable("NOM", "A");
		monId = IdDepuisNom(nom);
		place = std::atoi(Variable("PLACE", "0").c_str()) == 0 ? 0 : 1;
		port = std::atoi(Variable("PORT", "7777").c_str());
		sansFiltre = Variable("SANS_FILTRE", "0") == "1";
		interpolation = Variable("INTERPOLATION", "1") != "0";
		trace = Variable("TRACE", "0") == "1";
		if (!ReseauInit()) return false;
		sock = OuvreEcoute(port);
		debut = MaintenantMs();
		return sock != SOCK_INVALIDE;
	}

	PaquetPose Moi() const { return MaPose(monId, maTrame, place, HorlogeMs()); }

	void Tour(long long maintenant) {
		// 1. j'envoie ma pose vingt fois par seconde
		if (dernierEnvoi == 0) dernierEnvoi = maintenant - 50;
		while (maintenant - dernierEnvoi >= 50) { // un envoi tous les 50 ms exactement, meme si une image dure plus
			++maTrame;
			const PaquetPose p = Moi();
			Diffuse(sock, &p, (int)sizeof(p), port);
			dernierEnvoi += 50;
		}
		// 2. je lis tout ce qui est arrive, sans jamais attendre
		for (;;) {
			PaquetPose p;
			const int n = Recoit(sock, &p, (int)sizeof(p));
			if (n != (int)sizeof(p)) break;
			// >>> LE FILTRE : mes propres paquets reviennent par la diffusion. Je les ignore
			// avant tout autre test, sinon je dessine une tete a l'endroit exact de mes yeux.
			if (p.id == monId && !sansFiltre) {
				++miens;
				continue;
			}
			// <<<
			++recus;
			auto vu = derniereTrame.find(p.id);
			if (vu != derniereTrame.end() && p.trame <= vu->second) {
				++jetes; // paquet en retard ou doublon
				continue;
			}
			derniereTrame[p.id] = p.trame;
			Distante &d = distants[p.id];
			if (d.recuA != 0) {
				d.avant = d.dernier;
				d.avantA = d.recuA;
				d.aAvant = true;
			}
			d.dernier = p;
			d.recuA = maintenant;
		}
		// 3. un participant qui se tait depuis plus de 3 s disparait
		for (auto it = distants.begin(); it != distants.end();) {
			it = (maintenant - it->second.recuA > 3000) ? distants.erase(it) : std::next(it);
		}
	}

	bool interpolation = true;
	bool trace = false;
	mutable std::vector<V3> positionsAffichees; // main droite du participant distant, par image

	SceneVue Construit(long long maintenant) const {
		SceneVue s;
		const PaquetPose moi = Moi();
		const Quater q = Orientation(moi.tete);
		s.oeil = Position(moi.tete);
		s.avant = Tourne(q, { 0.f, 0.f, -1.f });
		s.haut = Tourne(q, { 0.f, 1.f, 0.f });

		// La couleur vient du rang de l'identifiant parmi TOUS les participants, moi compris :
		// les deux machines calculent le meme rang, donc la meme couleur.
		std::set<std::uint32_t> tous;
		tous.insert(monId);
		for (const auto &d : distants) tous.insert(d.first);

		for (const auto &d : distants) {
			size_t rang = 0;
			for (std::uint32_t id : tous) {
				if (id == d.first) break;
				++rang;
			}
			const PaquetPose affichee = Affichee(d.second, maintenant, interpolation);
			DessineParticipant(s.cubes, affichee, kPalette[rang % (sizeof(kPalette) / sizeof(kPalette[0]))]);
			if (s.distants == 0) {
				positionsAffichees.push_back(Position(affichee.droite));
				if (positionsAffichees.size() > 24) positionsAffichees.erase(positionsAffichees.begin());
				if (trace) {
					for (const V3 &p : positionsAffichees) s.cubes.push_back({ p, 0.03f, { 1.f, 1.f, 1.f } });
				}
			}
			++s.distants;
		}
		return s;
	}
};


// ---------------------------------------------------------------- les modes texte
namespace {

	// MODE=debit : de VRAIS paquets de 92 octets, envoyes un par un en UDP sur la boucle locale.
	// Le nombre d'octets est celui que sendto rend, en-tete compris. Une seconde simulee
	// = "cadence" envois par personne, sans attendre l'horloge : le compte est exact.
	int ModeDebit() {
		if (!ReseauInit()) {
			std::fprintf(stderr, "reseau indisponible\n");
			return 1;
		}
		const int portBanc = 7791; // ni le port de jeu, ni celui de la balise
		Sock reception = OuvreEcoute(portBanc);
		Sock envoi = OuvreEcoute(0); // port quelconque : socket d'emission
		if (reception == SOCK_INVALIDE || envoi == SOCK_INVALIDE) {
			std::fprintf(stderr, "socket impossible\n");
			return 1;
		}
		const int configurations[5][2] = { { 2, 20 }, { 8, 20 }, { 16, 20 }, { 8, 72 }, { 16, 72 } };
		for (const auto &cfg : configurations) {
			const int personnes = cfg[0];
			const int cadence = cfg[1];
			long long octetsEnvoyes = 0;
			long long paquets = 0;
			long long octetsRecus = 0;
			for (int envoiNumero = 1; envoiNumero <= cadence; ++envoiNumero) {
				for (int p = 0; p < personnes; ++p) {
					const PaquetPose paquet = MaPose(IdDepuisNom("p" + std::to_string(p)), (std::uint32_t)envoiNumero, p % 2, 0);
					const int n = EnvoieLocal(envoi, &paquet, (int)sizeof(paquet), portBanc);
					if (n > 0) {
						octetsEnvoyes += n;
						++paquets;
					}
				}
				// on vide la reception au passage, sans attendre
				for (;;) {
					char tampon[256];
					const int r = Recoit(reception, tampon, (int)sizeof(tampon));
					if (r <= 0) break;
					octetsRecus += r;
				}
			}
			for (int essai = 0; essai < 20; ++essai) { // laisse arriver les derniers
				char tampon[256];
				const int r = Recoit(reception, tampon, (int)sizeof(tampon));
				if (r <= 0) {
					std::this_thread::sleep_for(std::chrono::milliseconds(2));
					continue;
				}
				octetsRecus += r;
			}
			const long long parPersonneParEnvoi = (paquets > 0) ? octetsEnvoyes / paquets : 0;
			std::printf("personnes : %d, cadence : %d, octets : %lld, debit : %lld\n", personnes, cadence,
						parPersonneParEnvoi, octetsEnvoyes);
			std::fprintf(stderr, "  (%lld paquets envoyes, %lld octets recus par le banc)\n", paquets, octetsRecus);
		}
		Ferme(reception);
		Ferme(envoi);
		return 0;
	}

	std::vector<long long> LitPositions(const std::string &texte) {
		std::vector<long long> v;
		size_t debut = 0;
		while (debut <= texte.size()) {
			size_t fin = texte.find(',', debut);
			if (fin == std::string::npos) fin = texte.size();
			const std::string mot = texte.substr(debut, fin - debut);
			if (!mot.empty()) v.push_back(std::atoll(mot.c_str()));
			debut = fin + 1;
		}
		return v;
	}

	// MODE=interpolation : entre deux positions recues, "images" images ; multiplier avant de
	// diviser ; numerotation continue ; la derniere position recue donne la ligne finale.
	int ModeInterpolation() {
		const long long images = std::max(1, std::atoi(Variable("IMAGES", "4").c_str()));
		const std::vector<long long> positions = LitPositions(Variable("POSITIONS", "0,1000,400,900"));
		long long numero = 0;
		for (size_t s = 0; s + 1 < positions.size(); ++s) {
			const long long depart = positions[s];
			const long long arrivee = positions[s + 1];
			for (long long i = 0; i < images; ++i) {
				const long long fraction = i * 1000 / images;
				const long long position = depart + (arrivee - depart) * i / images;
				std::printf("image : %lld, fraction : %lld, position : %lld\n", numero, fraction, position);
				++numero;
			}
		}
		if (!positions.empty()) {
			std::printf("image : %lld, fraction : 1000, position : %lld\n", numero, positions.back());
		}
		return 0;
	}

	// MODE=extrapolation : une main avance a 1 mm par milliseconde, paquets toutes les 50 ms ;
	// les paquets s'arretent apres t = 1000. La position affichee suit la regle de la salle.
	int ModeExtrapolation() {
		const long long dernier = 1000;
		const long long periode = 50;
		const V3 p1 = { (float)(dernier - periode) / 1000.f, 0.f, 0.f };
		const V3 p2 = { (float)dernier / 1000.f, 0.f, 0.f };
		std::printf("borne d'extrapolation : %lld ms\n", BORNE_EXTRAPOLATION_MS);
		for (long long t = dernier; t <= dernier + 400; t += 25) {
			const V3 p = PositionAffichee(p1, dernier - periode, p2, dernier, t, true);
			std::printf("t : %lld ms, depuis le dernier paquet : %lld ms, position : %.0f mm\n", t, t - dernier,
						p.x * 1000.f);
		}
		return 0;
	}

	int ModeTexte(const std::string &mode) {
		if (mode == "debit") return ModeDebit();
		if (mode == "interpolation") return ModeInterpolation();
		if (mode == "extrapolation") return ModeExtrapolation();
		return -1; // pas un mode texte
	}

} // namespace

#ifdef SANS_MOTEUR
// Banc sans fenetre : sert a verifier le reseau, le filtre et la scene sans le moteur.
int main() {
	{
		const int texte = ModeTexte(Variable("MODE", ""));
		if (texte >= 0) return texte;
	}
	SessionJeu session;
	if (!session.Demarre()) {
		std::fprintf(stderr, "reseau indisponible\n");
		return 1;
	}
	const int secondes = std::atoi(Variable("DUREE", "4").c_str());
	long long suivant = MaintenantMs() + 1000;
	const long long fin = MaintenantMs() + secondes * 1000LL;
	while (MaintenantMs() < fin) {
		const long long now = MaintenantMs();
		session.Tour(now);
		if (now >= suivant) {
			const SceneVue s = session.Construit(MaintenantMs());
			std::printf("%s : distants %d, cubes a dessiner %zu, recus %lld, miens ignores %lld, jetes %lld\n",
						session.nom.c_str(), s.distants, s.cubes.size(), session.recus, session.miens, session.jetes);
			suivant += 1000;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	Ferme(session.sock);
	return 0;
}
#else
int nkmain(const NkEntryState &state) {
	(void)state;

	{
		const int texte = ModeTexte(Variable("MODE", ""));
		if (texte >= 0) return texte; // debit, interpolation, extrapolation : pas de fenetre
	}

	SessionJeu session;
	if (!session.Demarre()) {
		std::fprintf(stderr, "le reseau n'a pas pu s'ouvrir (port %d deja pris ?)\n", session.port);
		return 1;
	}
	const int secondeCapture = std::atoi(Variable("SECONDE_CAPTURE", "-1").c_str());
	const std::string chemin = Variable("IMAGE_OUT", "vue.png");

	NkWindowConfig cfg;
	cfg.title = "Banc";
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
	od.name = "ParticipantCible";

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

	std::printf("%s : place %d, port %d, filtre de mes paquets : %s\n", session.nom.c_str(), session.place,
				session.port, session.sansFiltre ? "DESACTIVE" : "actif");

	bool tourne = true;
	bool aCapturer = false;
	long long prochainCompte = 0;
	int imagesApresCapture = 0;
	int image = 0;

	while (tourne && fenetre.IsOpen()) {
		NkEvent *ev = nullptr;
		while (NkEvents().PollEvent(ev)) {
			if (ev->As<NkWindowCloseEvent>() != nullptr) tourne = false;
		}
		if (!tourne) break;
		++image;

		const long long maintenant = MaintenantMs();
		session.Tour(maintenant);
		const SceneVue scene = session.Construit(maintenant);

		if (maintenant >= prochainCompte) {
			std::printf("distants vus : %d, recus : %lld, mes paquets ignores : %lld, jetes : %lld\n", scene.distants,
						session.recus, session.miens, session.jetes);
			prochainCompte = maintenant + 1000;
		}

		if (rEcran->BeginFrame()) {
			NkICommandBuffer *cmd = rEcran->GetCmd();
			NkRender3D *r3d = renderer->GetRender3D();
			renderer->FlushGraphRebuilds();
			r3d->ResetFrame();

			NkCamera3DData cd;
			cd.position = { scene.oeil.x, scene.oeil.y, scene.oeil.z };
			cd.target = { scene.oeil.x + scene.avant.x, scene.oeil.y + scene.avant.y, scene.oeil.z + scene.avant.z };
			cd.up = { scene.haut.x, scene.haut.y, scene.haut.z };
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

			// Le monde : un sol et un mur du fond, pour situer la scene.
			NkDrawCall3D sol;
			sol.mesh = renderer->GetMeshSystem()->GetPlane();
			sol.transform = NkMat4f::Translate({ 0.f, 0.f, 0.f }) * NkMat4f::Scale({ 8.f, 1.f, 8.f });
			sol.aabb = { { -4.f, -0.01f, -4.f }, { 4.f, 0.01f, 4.f } };
			sol.tint = { 0.55f, 0.38f, 0.22f };
			sol.metallic = 0.f;
			sol.roughness = 0.8f;
			r3d->Submit(sol);
			{
				const NkVec3f c = { 0.f, 1.25f, -3.05f };
				NkDrawCall3D mur;
				mur.mesh = renderer->GetMeshSystem()->GetCube();
				mur.transform = NkMat4f::Translate(c) * NkMat4f::Scale({ 8.2f, 2.5f, 0.1f });
				mur.aabb = { { c.x - 4.1f, c.y - 1.25f, c.z - 0.05f }, { c.x + 4.1f, c.y + 1.25f, c.z + 0.05f } };
				mur.tint = { 0.85f, 0.82f, 0.75f };
				mur.metallic = 0.f;
				mur.roughness = 0.7f;
				r3d->Submit(mur);
			}

			// Les participants (les autres, jamais moi sauf si le filtre est desactive).
			for (const PetitCube &k : scene.cubes) {
				const NkVec3f c = { k.centre.x, k.centre.y, k.centre.z };
				const float t = k.taille;
				NkDrawCall3D dc;
				dc.mesh = renderer->GetMeshSystem()->GetCube();
				dc.transform = NkMat4f::Translate(c) * NkMat4f::Scale({ t, t, t });
				dc.aabb = { { c.x - t * 0.5f, c.y - t * 0.5f, c.z - t * 0.5f },
							{ c.x + t * 0.5f, c.y + t * 0.5f, c.z + t * 0.5f } };
				dc.tint = { k.couleur.x, k.couleur.y, k.couleur.z };
				dc.metallic = 0.f;
				dc.roughness = 0.6f;
				r3d->Submit(dc);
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

		// Capture : meme seconde de l'horloge sur les deux programmes. On exige que l'autre
		// soit visible (au moins un participant distant), sinon la vue ne prouve rien.
		if (secondeCapture >= 0 && !aCapturer && scene.distants > 0 && maintenant - session.debut > 3000) {
			const long long s = HorlogeMs() / 1000;
			if ((int)(s % 60) == secondeCapture) {
				aCapturer = true;
				std::printf("capture demandee a l'instant %lld ms (horloge)\n", HorlogeMs());
			}
		}
		if (aCapturer && ++imagesApresCapture >= 1) {
			tourne = false; // la derniere image rendue est celle de l'instant choisi
		}
	}

	if (aCapturer) {
		const bool ok = cible->Capture(chemin.c_str());
		std::printf("capture -> %s (%s)\n", chemin.c_str(), ok ? "ok" : "echec");
	}

	Ferme(session.sock);
	NkRenderer::Destroy(renderer);
	NkRenderer::Destroy(rEcran);
	NkDeviceFactory::Destroy(device);
	return 0;
}
#endif
