# Exo 5 : la composition

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

`Compose(a, b)` est la pose qui applique **b d'abord, puis a** : `q = qa · qb`, `position = qa · pb + pa`. Vérification : sur un cas, composer puis appliquer doit donner le même résultat qu'appliquer l'une après l'autre.

## Code

```cpp
// exo5 : la composition de deux poses. Entree : pose a, pose b, point.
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

// Compose(a, b) : la pose qui applique b d'abord, puis a.
// q = qa * qb ; p = qa * pb + pa.
static Pose Compose(const Pose &a, const Pose &b) { return { Add(Rotate(a.q, b.p), a.p), Mul(a.q, b.q) }; }
static V Appliquer(const Pose &s, V pt) { return Add(Rotate(s.q, pt), s.p); }

int main() {
	Pose a, b; V pt;
	if (!Read(a) || !Read(b) || !Read(pt)) { std::fprintf(stderr, "attendu : deux poses (7 reels chacune) puis un point\n"); return 1; }
	const V uneApresLautre = Appliquer(a, Appliquer(b, pt)); // b puis a
	const V composee = Appliquer(Compose(a, b), pt);		 // compose puis applique
	const V ecart = Sub(composee, uneApresLautre);
	std::printf("l'une apres l'autre : "); Print(uneApresLautre);
	std::printf("compose puis applique : "); Print(composee);
	std::printf("ecart : %.3e\n", std::sqrt(ecart.x * ecart.x + ecart.y * ecart.y + ecart.z * ecart.z));
	return 0;
}
```

## Résultat

**a : position (1, 2, 3), quart de tour autour de y ; b : position (0.5, 0, 0), quart de tour autour de x ; point (0, 1, 0)**

Entrée : `1 2 3  0 0.7071067811865476 0 0.7071067811865476   0.5 0 0  0.7071067811865476 0 0 0.7071067811865476  0 1 0`

```
l'une apres l'autre : 2.0000 2.0000 2.5000
compose puis applique : 2.0000 2.0000 2.5000
ecart : 4.965e-16
```

Les deux points sont identiques et l'écart est de l'ordre de 1e−16.
