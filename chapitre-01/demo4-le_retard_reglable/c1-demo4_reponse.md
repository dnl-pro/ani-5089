# Demo 4 : le retard réglable

## Le programme

Un carré suit la souris avec un retard réglable de 0 à 200 ms (le vrai curseur est caché). Mode libre : flèche haut / bas = retard de +20 / −20 ms. Mode test : `T` démarre, 11 retards (0 à 200 ms) plus trois essais à 0 ms **dans un ordre mélangé** sans que la personne voie le retard ; l'opérateur note `Y` (« ça va ») ou `N` (« pas bien ») ; le fichier de résultats donne le seuil et les fausses alertes à 0 ms.

```cpp
// demo4 : le retard reglable. Un carre suit la souris avec un retard de 0 a 200 ms.
//
//   Lancer :  retard.exe personne1        (le nom sert au fichier de resultats retard_personne1.txt)
//
//   Mode libre (pour regler) : fleche haut / bas = retard +20 / -20 ms (affiche dans le titre).
//   Mode test (la personne ne voit pas le retard) :
//     T       demarre le test : 11 retards (0 a 200 ms, par pas de 20) + 3 essais a 0 ms,
//             dans un ordre MELANGE (graine differente a chaque lancement)
//     Y / N   l'operateur note la reponse de la personne : "ca va" (Y) ou "pas bien" (N),
//             puis l'essai suivant demarre tout seul
//     Echap   quitte
//   A la fin du test, le fichier retard_<nom>.txt contient les essais dans l'ordre, le seuil
//   (plus petit retard juge "pas bien") et le nombre de fausses alertes a 0 ms.
#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

struct Echantillon { double t; int x, y; };

static double Maintenant() { // en millisecondes
	static LARGE_INTEGER f = [] { LARGE_INTEGER v; QueryPerformanceFrequency(&v); return v; }();
	LARGE_INTEGER c;
	QueryPerformanceCounter(&c);
	return 1000.0 * (double)c.QuadPart / (double)f.QuadPart;
}

static bool g_quitter = false;
static LRESULT CALLBACK Proc(HWND h, UINT m, WPARAM w, LPARAM l) {
	switch (m) {
	case WM_SETCURSOR: SetCursor(NULL); return TRUE; // le vrai curseur est cache : seul le carre retarde est visible
	case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, GetSysColorBrush(COLOR_WINDOW)); return 1; }
	case WM_CLOSE: g_quitter = true; return 0;
	}
	return DefWindowProcA(h, m, w, l);
}

int main(int argc, char **argv) {
	const std::string nom = (argc > 1) ? argv[1] : "essai";

	WNDCLASSA wc = {};
	wc.lpfnWndProc = Proc;
	wc.hInstance = GetModuleHandleA(NULL);
	wc.lpszClassName = "RetardReglable";
	RegisterClassA(&wc);
	HWND fenetre = CreateWindowA("RetardReglable", "retard", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 100, 100, 1000, 700, NULL, NULL, wc.hInstance, NULL);
	if (!fenetre) { std::fprintf(stderr, "fenetre impossible\n"); return 1; }

	std::vector<Echantillon> hist;
	int retard = 0;				  // ms, applique au carre
	bool test = false;
	std::vector<int> ordre;		  // retards du test, melanges
	std::vector<int> reponses;	  // 1 = ca va, 0 = pas bien
	size_t essai = 0;
	RECT ancien = { 0, 0, 0, 0 };
	bool touches[256] = {};

	auto lancerEssai = [&]() {
		retard = ordre[essai];
		char t[64];
		std::snprintf(t, sizeof(t), "essai %d / %d", (int)essai + 1, (int)ordre.size()); // PAS de retard affiche
		SetWindowTextA(fenetre, t);
	};
	auto ecrireResultats = [&]() {
		const std::string fichier = "retard_" + nom + ".txt";
		std::FILE *f = std::fopen(fichier.c_str(), "wb");
		if (!f) return;
		int seuil = -1, fausses = 0, zeros = 0;
		for (size_t i = 0; i < ordre.size(); ++i) {
			std::fprintf(f, "essai : %d, retard : %d ms, reponse : %s\n", (int)i + 1, ordre[i], reponses[i] ? "ca va" : "pas bien");
			if (ordre[i] == 0) { ++zeros; if (!reponses[i]) ++fausses; }
			else if (!reponses[i] && (seuil < 0 || ordre[i] < seuil)) seuil = ordre[i];
		}
		if (seuil >= 0) std::fprintf(f, "seuil : %d ms\n", seuil); else std::fprintf(f, "seuil : aucun (jamais \"pas bien\")\n");
		std::fprintf(f, "fausses alertes a 0 ms : %d / %d\n", fausses, zeros);
		std::fclose(f);
	};

	while (!g_quitter) {
		MSG msg;
		while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&msg); DispatchMessageA(&msg); }

		// clavier (sans dependre des messages : detection de front)
		auto front = [&](int vk) { bool now = (GetAsyncKeyState(vk) & 0x8000) != 0; bool r = now && !touches[vk]; touches[vk] = now; return r; };
		if (GetForegroundWindow() == fenetre) {
			if (front(VK_ESCAPE)) g_quitter = true;
			if (!test) {
				if (front(VK_UP) && retard < 200) { retard += 20; char t[64]; std::snprintf(t, sizeof(t), "retard %d ms (mode libre)", retard); SetWindowTextA(fenetre, t); }
				if (front(VK_DOWN) && retard > 0) { retard -= 20; char t[64]; std::snprintf(t, sizeof(t), "retard %d ms (mode libre)", retard); SetWindowTextA(fenetre, t); }
				if (front('T')) {
					ordre.clear(); reponses.clear();
					for (int d = 0; d <= 200; d += 20) ordre.push_back(d);
					ordre.push_back(0); ordre.push_back(0); ordre.push_back(0);
					std::mt19937 g((unsigned)GetTickCount());
					std::shuffle(ordre.begin(), ordre.end(), g);
					test = true; essai = 0; lancerEssai();
				}
			} else {
				bool oui = front('Y'), non = front('N');
				if (oui || non) {
					reponses.push_back(oui ? 1 : 0);
					if (++essai >= ordre.size()) { ecrireResultats(); test = false; retard = 0; SetWindowTextA(fenetre, "test termine : fichier ecrit"); }
					else lancerEssai();
				}
			}
		}

		// on enregistre la position de la souris, puis on dessine la position d'il y a "retard" ms
		POINT p; GetCursorPos(&p); ScreenToClient(fenetre, &p);
		const double t = Maintenant();
		hist.push_back({ t, (int)p.x, (int)p.y });
		while (hist.size() > 2 && hist.front().t < t - 500.0) hist.erase(hist.begin());
		const double cible = t - retard;
		Echantillon e = hist.back();
		if (retard > 0) { e = hist.front(); for (const Echantillon &s : hist) if (s.t <= cible) e = s; }

		HDC dc = GetDC(fenetre);
		RECT neuf = { e.x - 14, e.y - 14, e.x + 14, e.y + 14 };
		if (neuf.left != ancien.left || neuf.top != ancien.top) {
			FillRect(dc, &ancien, GetSysColorBrush(COLOR_WINDOW));
			FillRect(dc, &neuf, GetSysColorBrush(COLOR_HIGHLIGHT));
			ancien = neuf;
		}
		ReleaseDC(fenetre, dc);
		Sleep(0);
	}
	DestroyWindow(fenetre);
	return 0;
}
```

## Seuils observés

Le retard a été augmenté progressivement par paliers jusqu'à ce que chaque personne sente un décalage entre la souris et le point à l'écran.

| Participant | Seuil ressenti |
|---|---:|
| Personne 1 | 20 ms |
| Personne 2 | 30 ms |
| Personne 3 | 40 ms |

Seuil moyen : **30 ms**. Limite du protocole : en montant toujours dans le même sens, la personne sait que ça va empirer et cherche le moment : les seuils sont probablement un peu trop bas. Le mode test mélangé du programme sert à refaire la mesure sans ce biais.

## Conclusion : seuils et budget d'une image

Le budget d'une image du chapitre est de 11,1 ms à 90 Hz (13,9 ms à 72 Hz) pour environ 20 ms au total. Mes seuils (20, 30 et 40 ms) sont **au niveau ou au-dessus** du budget total de 20 ms et **au-dessus** d'une image (jusqu'à trois images à 72 Hz) : avec une souris, un retard de l'ordre de la durée d'une à trois images se sent déjà.

Pour un casque c'est plus sévère : le retard n'y est pas lu sur un écran, il est **envoyé dans la tête**. L'oreille interne dit « ma tête a tourné » et l'image, en retard, dit encore « elle n'a pas bougé » : c'est le conflit du malaise. Le budget doit donc rester sous ce que la main sent sur une souris : environ 20 ms pour tout le chemin, et chaque étape doit se contenter de quelques millisecondes.
