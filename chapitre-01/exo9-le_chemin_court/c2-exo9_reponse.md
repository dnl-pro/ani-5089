# Exo 9 : le chemin court

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

La vitesse angulaire entre deux orientations `a` et `b` séparées de `dt` : rotation relative `d = conj(a) · b`, angle `2·atan2(|vecteur|, w)`, vitesse = axe × angle / dt. Avec le **forçage du chemin court** : si `d.w < 0`, on remplace `d` par `−d` (la même rotation, par l'autre quaternion, celle d'angle ≤ π). Sans ce forçage, deux quaternions `q` et `−q`, qui sont la même orientation, donnent un résultat absurde. Ici : deux orientations séparées de 0,01 rad, la seconde écrite avec le signe opposé, dt = 1/72 s.

## Code

```cpp
// exo9 : le chemin court. Vitesse angulaire entre deux orientations, avec et sans le forcage.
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

// Vitesse angulaire entre deux orientations a et b separees de dt secondes.
static V Omega(Q a, Q b, double dt, bool cheminCourt) {
	Q d = Mul(Conj(a), b); // rotation relative (dans le repere de a)
	if (cheminCourt) {	   // les trois lignes du chemin court
		if (d.w < 0) {
			d = { -d.x, -d.y, -d.z, -d.w };
		}
	}
	const double s = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
	const double angle = 2.0 * std::atan2(s, d.w);
	const double k = (s > 1e-12) ? angle / s / dt : 0.0;
	return { d.x * k, d.y * k, d.z * k };
}
static Q AxeY(double angle) { return { 0, std::sin(angle * 0.5), 0, std::cos(angle * 0.5) }; }
int main() {
	const double dt = 1.0 / 72.0;
	const Q a = AxeY(0.3), b = Mul(a, AxeY(0.01));
	const Q bOppose = { -b.x, -b.y, -b.z, -b.w }; // meme orientation, signe oppose
	auto aff = [&](const char *t, V v) { std::printf("%s %.4f %.4f %.4f (norme %.4f rad/s)\n", t, Net(v.x), Net(v.y), Net(v.z), std::sqrt(v.x*v.x + v.y*v.y + v.z*v.z)); };
	std::printf("orientations proches, signes opposes : q et -q\n");
	aff("avec chemin court :", Omega(a, bOppose, dt, true));
	aff("sans chemin court :", Omega(a, bOppose, dt, false));
	aff("a vitesse attendue :", { 0, 0.01 / dt, 0 });
	return 0;
}
```

## Résultat : avec et sans

```
orientations proches, signes opposes : q et -q
avec chemin court : 0.0000 0.7200 0.0000 (norme 0.7200 rad/s)
sans chemin court : 0.0000 -451.6693 0.0000 (norme 451.6693 rad/s)
a vitesse attendue : 0.0000 0.7200 0.0000 (norme 0.7200 rad/s)
```

Avec le chemin court on retrouve 0,72 rad/s, la valeur attendue (0,01 / dt). Sans, le calcul lit un delta minuscule comme un tour presque complet dans l'autre sens : 451,67 rad/s, environ 627 fois trop, et le signe est inversé.
