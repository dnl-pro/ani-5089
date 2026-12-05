# Exo 3 : l'ordre inverse

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

On reprend l'exo 2 et on ajoute une seconde fonction qui applique **la translation d'abord, puis la rotation** : `R(p + t)`. La première fait `R(p) + t`.

## Code

```cpp
// exo3 : l'ordre inverse. Les deux applications d'une pose a un point.
// Entree : px py pz qx qy qz qw (pose), puis x y z (point).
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

static V RotationPuisTranslation(const Pose &s, V pt) { return Add(Rotate(s.q, pt), s.p); } // R(pt) + t
static V TranslationPuisRotation(const Pose &s, V pt) { return Rotate(s.q, Add(pt, s.p)); } // R(pt + t)

int main() {
	Pose s; V pt;
	if (!Read(s) || !Read(pt)) { std::fprintf(stderr, "attendu : 7 reels (pose) puis 3 reels (point)\n"); return 1; }
	std::printf("rotation puis translation : "); Print(RotationPuisTranslation(s, pt));
	std::printf("translation puis rotation : "); Print(TranslationPuisRotation(s, pt));
	return 0;
}
```

## Résultats : les deux ordres donnent des points différents

**Pose : position (1, 2, 3), quart de tour autour de y ; point (0, 0, −1)**

Entrée : `1 2 3  0 0.7071067811865476 0 0.7071067811865476  0 0 -1`

```
rotation puis translation : 0.0000 2.0000 3.0000
translation puis rotation : 2.0000 2.0000 -1.0000
```

## Un cas où les deux coïncident, et pourquoi

**Pose : position (0, 5, 0), quart de tour autour de y ; point (1, 0, 0)**

Entrée : `0 5 0  0 0.7071067811865476 0 0.7071067811865476  1 0 0`

```
rotation puis translation : 0.0000 5.0000 -1.0000
translation puis rotation : 0.0000 5.0000 -1.0000
```

Pourquoi : `R(p + t) = R(p) + R(t)`, car la rotation est linéaire. Les deux ordres donnent donc le même point exactement quand `R(t) = t`, c'est-à-dire quand la translation est **portée par l'axe de la rotation** (ici t = (0, 5, 0) et l'axe est y : la rotation ne bouge pas t). C'est aussi vrai si t = 0 ou si la rotation est l'identité. Dans tous les autres cas, les deux ordres diffèrent : les opérations ne commutent pas.
