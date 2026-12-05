# Exo 8 : l'extrapolation

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

`Extrapoler(pose, v, w, dt)` fait avancer la pose pendant `dt` secondes avec une vitesse linéaire `v` (m/s) et une vitesse angulaire `w` (rad/s, dans le monde) constantes : `position += v·dt` ; l'orientation est multipliée à gauche par la rotation d'axe `w/|w|` et d'angle `|w|·dt`, puis renormalisée. **Cas d'une vitesse angulaire nulle** : il n'y a pas d'axe (on divisait `w` par sa norme, soit 0), donc on rend l'orientation inchangée, sans division par zéro.

Entrée : pose (7), v (3), w (3), dt. Sortie : la pose extrapolée (7 nombres).

## Code

```cpp
// exo8 : l'extrapolation d'une pose a vitesses constantes.
// Entree : pose (px py pz qx qy qz qw), v (3), w (3), dt. Sortie : la pose extrapolee (7 nombres).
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

// Extrapole la pose : vitesse lineaire v (m/s, monde) et angulaire w (rad/s, monde) constantes pendant dt.
static Pose Extrapoler(const Pose &s, V v, V w, double dt) {
	Pose r = s;
	r.p = Add(s.p, { v.x * dt, v.y * dt, v.z * dt });
	const double norme = std::sqrt(w.x * w.x + w.y * w.y + w.z * w.z);
	if (norme < 1e-12) {
		return r; // vitesse angulaire nulle : pas d'axe, pas de division par zero, l'orientation ne change pas
	}
	const double angle = norme * dt, s2 = std::sin(angle * 0.5) / norme;
	const Q dq = { w.x * s2, w.y * s2, w.z * s2, std::cos(angle * 0.5) };
	Q q = Mul(dq, s.q);
	const double n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
	r.q = { q.x / n, q.y / n, q.z / n, q.w / n };
	return r;
}
int main() {
	Pose s; V v, w; double dt;
	if (!Read(s) || !Read(v) || !Read(w) || !(std::cin >> dt)) { std::fprintf(stderr, "attendu : pose (7), v (3), w (3), dt\n"); return 1; }
	const Pose r = Extrapoler(s, v, w, dt);
	std::printf("%.4f %.4f %.4f %.4f %.4f %.4f %.4f\n", Net(r.p.x), Net(r.p.y), Net(r.p.z), Net(r.q.x), Net(r.q.y), Net(r.q.z), Net(r.q.w));
	return 0;
}
```

## Résultats

**Pose : position (0, 1, 0), identité ; v (1, 0, 0) ; w (0, 0.5, 0) ; dt 0.1**

Entrée : `0 1 0  0 0 0 1   1 0 0   0 0.5 0   0.1`

```
0.1000 1.0000 0.0000 0.0000 0.0250 0.0000 0.9997
```

**Même cas, mais vitesse angulaire nulle**

Entrée : `0 1 0  0 0 0 1   1 0 0   0 0 0   0.1`

```
0.1000 1.0000 0.0000 0.0000 0.0000 0.0000 1.0000
```

Premier cas : la position avance de 0,1 ; l'angle est 0,5 × 0,1 = 0,05 rad autour de y, soit le quaternion (0, sin 0,025, 0, cos 0,025) = (0, 0,0250, 0, 0,9997). Deuxième cas : seule la position change, l'orientation reste (0, 0, 0, 1).
