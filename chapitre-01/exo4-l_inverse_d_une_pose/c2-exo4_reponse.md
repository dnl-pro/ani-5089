# Exo 4 : l'inverse d'une pose

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

`Inverser(pose)` est écrit à la main : le quaternion devient son **conjugué** (rotation inverse pour un quaternion unitaire) et la position devient la **position opposée, tournée par ce conjugué** : `inverse = (conj(q), −conj(q)·p)`. Vérification : on applique la pose à un point, puis l'inverse au résultat, et on affiche l'écart au point de départ.

## Code

```cpp
// exo4 : l'inverse d'une pose, a la main, puis verification par l'aller-retour.
// Entree : pose (7 reels), point (3 reels).
#include <cmath>
#include <cstdio>
#include <iostream>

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

// Inverse a la main : le quaternion devient son conjugue, la position devient
// la position opposee, tournee par ce conjugue : inv = (conj(q), -conj(q) * p).
static Pose Inverser(const Pose &s) {
	const Q qi = Conj(s.q);
	const V r = Rotate(qi, s.p);
	return { { -r.x, -r.y, -r.z }, qi };
}
static V Appliquer(const Pose &s, V pt) { return Add(Rotate(s.q, pt), s.p); }

int main() {
	Pose s; V pt;
	if (!Read(s) || !Read(pt)) { std::fprintf(stderr, "attendu : 7 reels (pose) puis 3 reels (point)\n"); return 1; }
	const V aller = Appliquer(s, pt);
	const V retour = Appliquer(Inverser(s), aller);
	const V ecart = Sub(retour, pt);
	std::printf("point transforme : "); Print(aller);
	std::printf("point retrouve : "); Print(retour);
	std::printf("ecart : %.3e\n", std::sqrt(ecart.x * ecart.x + ecart.y * ecart.y + ecart.z * ecart.z));
	return 0;
}
```

## Résultat

**Pose : position (1, 2, 3), quaternion (1, 2, 3, 4) normalisé ; point (4, −1, 2)**

Entrée : `1 2 3  0.18257418583505536 0.3651483716701107 0.5477225575051661 0.7302967433402214  4 -1 2`

```
point transforme : 3.6667 5.6667 2.3333
point retrouve : 4.0000 -1.0000 2.0000
ecart : 9.930e-16
```

L'écart est de l'ordre de 1e−16 : nul aux arrondis près.
