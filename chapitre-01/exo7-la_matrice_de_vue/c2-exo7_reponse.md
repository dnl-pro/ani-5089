# Exo 7 : la matrice de vue

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

La matrice de vue est l'inverse de la matrice de la pose de la tête. Deux versions :

1. **générale** : on construit la matrice 4×4 de la pose, puis une inversion générale (Gauss-Jordan avec pivot) ;
2. **directe** : on construit la vue avec le **conjugué du quaternion** et la **translation opposée tournée par ce conjugué**.

Entrée : une pose. Sortie : les coefficients, ligne par ligne, des deux versions. Puis on passe une pose **dégénérée** (quaternion nul, donc une partie rotation de déterminant 0) aux deux.

## Code

```cpp
// exo7 : la matrice de vue, par inversion generale et par construction directe.
// Entree : pose (7 reels). Sortie : les coefficients (ligne par ligne) des deux versions, puis le cas degenere.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <utility>

// Convention du module : main droite, x = droite, y = haut, z = vers l'arriere,
// donc l'avant est -z. Quaternion note (x, y, z, w), w = partie reelle.
struct V { double x, y, z; };
struct Q { double x, y, z, w; };
struct Pose { V p; Q q; };

[[maybe_unused]] static double Net(double v) { return (std::fabs(v) < 5e-5) ? 0.0 : v; } // evite "-0.0000"
[[maybe_unused]] static V Cross(V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
[[maybe_unused]] static Q Conj(Q a) { return { -a.x, -a.y, -a.z, a.w }; }
[[maybe_unused]] static Q Mul(Q a, Q b) { // Hamilton : a * b applique b d'abord, puis a
	return { a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
			 a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
}
[[maybe_unused]] static V Rotate(Q q, V v) { // v + 2w(u x v) + 2 u x (u x v)
	const V u = { q.x, q.y, q.z };
	const V t = Cross(u, v);
	const V t2 = { 2 * t.x, 2 * t.y, 2 * t.z };
	const V c = Cross(u, t2);
	return { v.x + q.w * t2.x + c.x, v.y + q.w * t2.y + c.y, v.z + q.w * t2.z + c.z };
}
[[maybe_unused]] static V Add(V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
[[maybe_unused]] static V Sub(V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
[[maybe_unused]] static void Print(V v) { std::printf("%.4f %.4f %.4f\n", Net(v.x), Net(v.y), Net(v.z)); }
[[maybe_unused]] static bool Read(Pose &s) { return (bool)(std::cin >> s.p.x >> s.p.y >> s.p.z >> s.q.x >> s.q.y >> s.q.z >> s.q.w); }
[[maybe_unused]] static bool Read(V &v) { return (bool)(std::cin >> v.x >> v.y >> v.z); }

// ---- version 1 : matrice 4x4 de la pose, puis inversion generale (Gauss-Jordan) ----
struct M4 { double m[4][4]; };
// Matrice de rotation ecrite avec w^2 + x^2 - y^2 - z^2 (valable pour un quaternion unitaire).
static M4 DeLaPose(const Pose &s) {
	const double x = s.q.x, y = s.q.y, z = s.q.z, w = s.q.w;
	M4 r = { { { w*w + x*x - y*y - z*z, 2*(x*y - w*z), 2*(x*z + w*y), s.p.x },
			   { 2*(x*y + w*z), w*w - x*x + y*y - z*z, 2*(y*z - w*x), s.p.y },
			   { 2*(x*z - w*y), 2*(y*z + w*x), w*w - x*x - y*y + z*z, s.p.z },
			   { 0, 0, 0, 1 } } };
	return r;
}
// Inversion generale. Un pivot nul : elle rend l'identite, SANS rien dire (c'est le comportement observe plus bas).
static M4 InversionGenerale(M4 a) {
	M4 id = { { { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }, { 0, 0, 0, 1 } } };
	M4 inv = id;
	for (int c = 0; c < 4; ++c) {
		int p = c;
		for (int r = c + 1; r < 4; ++r) if (std::fabs(a.m[r][c]) > std::fabs(a.m[p][c])) p = r;
		if (std::fabs(a.m[p][c]) < 1e-12) return id;
		for (int k = 0; k < 4; ++k) { std::swap(a.m[c][k], a.m[p][k]); std::swap(inv.m[c][k], inv.m[p][k]); }
		const double d = a.m[c][c];
		for (int k = 0; k < 4; ++k) { a.m[c][k] /= d; inv.m[c][k] /= d; }
		for (int r = 0; r < 4; ++r) if (r != c) {
			const double f = a.m[r][c];
			for (int k = 0; k < 4; ++k) { a.m[r][k] -= f * a.m[c][k]; inv.m[r][k] -= f * inv.m[c][k]; }
		}
	}
	return inv;
}
// ---- version 2 : la vue construite directement : conjugue du quaternion, translation opposee tournee ----
static M4 VueDirecte(const Pose &s) {
	const Q qi = Conj(s.q);
	const V r = Rotate(qi, s.p);
	return DeLaPose({ { -r.x, -r.y, -r.z }, qi });
}
static void Affiche(const char *nom, const M4 &a) {
	std::printf("%s\n", nom);
	for (int i = 0; i < 4; ++i) std::printf("%.4f %.4f %.4f %.4f\n", Net(a.m[i][0]), Net(a.m[i][1]), Net(a.m[i][2]), Net(a.m[i][3]));
}
int main() {
	Pose s;
	if (!Read(s)) { std::fprintf(stderr, "attendu : 7 reels (pose)\n"); return 1; }
	Affiche("generale :", InversionGenerale(DeLaPose(s)));
	Affiche("directe :", VueDirecte(s));
	// Pose degeneree : quaternion nul (norme 0), donc partie rotation nulle, determinant 0.
	const Pose nulle = { s.p, { 0, 0, 0, 0 } };
	Affiche("degeneree, generale :", InversionGenerale(DeLaPose(nulle)));
	Affiche("degeneree, directe :", VueDirecte(nulle));
	return 0;
}
```

## Résultat

**Pose : position (1, 2, 3), quart de tour autour de y**

Entrée : `1 2 3 0 0.7071067811865476 0 0.7071067811865476`

```
generale :
0.0000 0.0000 -1.0000 3.0000
0.0000 1.0000 0.0000 -2.0000
1.0000 0.0000 0.0000 -1.0000
0.0000 0.0000 0.0000 1.0000
directe :
0.0000 0.0000 -1.0000 3.0000
0.0000 1.0000 0.0000 -2.0000
1.0000 0.0000 0.0000 -1.0000
0.0000 0.0000 0.0000 1.0000
degeneree, generale :
1.0000 0.0000 0.0000 0.0000
0.0000 1.0000 0.0000 0.0000
0.0000 0.0000 1.0000 0.0000
0.0000 0.0000 0.0000 1.0000
degeneree, directe :
0.0000 0.0000 0.0000 -1.0000
0.0000 0.0000 0.0000 -2.0000
0.0000 0.0000 0.0000 -3.0000
0.0000 0.0000 0.0000 1.0000
```

Pour une pose valide, les deux versions donnent exactement la même matrice.

## Ce que la version générale rend pour la pose dégénérée

Elle rend **l'identité, sans aucun message** : un pivot nul est détecté, et la fonction rend une matrice valide qui est fausse. La caméra serait alors collée à l'origine du monde et ne suivrait plus la tête, sans plantage, sans erreur, sans journal. La version directe, elle, rend une matrice sans rapport avec la pose (zéros, et la translation qui devient l'opposé de la position non tournée) : elle ne dit rien non plus, mais au moins elle ne cache pas le problème derrière une identité qui a l'air normale. Dans les deux cas il faut **tester la norme du quaternion** (ou le déterminant) et le dire.
