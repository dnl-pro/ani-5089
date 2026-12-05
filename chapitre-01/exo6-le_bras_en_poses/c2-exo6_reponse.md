# Exo 6 : le bras en poses

Convention du module (fixée une fois pour toutes) : repère main droite, **x = droite, y = haut, z = vers l'arrière**, donc l'**avant est −z**. Les quaternions s'écrivent (x, y, z, w) avec w la partie réelle, normalisés ; `q * v` tourne le vecteur `v`.

Un bras articulé à trois segments : une **épaule** à l'origine, un **coude** à un bras (0,30 m) de l'épaule, une **main** à un avant-bras (0,25 m) du coude. Chaque articulation porte sa pose dans le repère de la précédente ; la pose d'une articulation dans le monde est celle de son parent composée avec la sienne : `monde(enfant) = Compose(monde(parent), locale(enfant))`.

Réglage : l'épaule est tournée de 90° autour de y ; le coude est plié de 90° autour de z ; la main est dans le prolongement.

## Code

```cpp
// exo6 : un bras articule a trois segments (epaule, coude, main) en poses.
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

static Pose Compose(const Pose &a, const Pose &b) { return { Add(Rotate(a.q, b.p), a.p), Mul(a.q, b.q) }; }
static Q AxeQ(V axe, double angle) { const double s = std::sin(angle * 0.5); return { axe.x * s, axe.y * s, axe.z * s, std::cos(angle * 0.5) }; }

int main() {
	const double pi = 3.14159265358979323846;
	const double bras = 0.30, avantBras = 0.25; // longueurs en metres
	// Chaque pose est dans le repere de son parent.
	const Pose epaule = { { 0, 0, 0 }, AxeQ({ 0, 1, 0 }, pi / 2) };			  // dans le monde : tournee de 90 degres autour de y
	const Pose coude = { { bras, 0, 0 }, AxeQ({ 0, 0, 1 }, pi / 2) };			  // a un bras de l'epaule, plie de 90 degres autour de z
	const Pose main = { { avantBras, 0, 0 }, AxeQ({ 0, 0, 1 }, 0.0) };		  // a un avant-bras du coude
	// Pose dans le monde = pose du parent composee avec la sienne.
	const Pose coudeMonde = Compose(epaule, coude);
	const Pose mainMonde = Compose(coudeMonde, main);
	std::printf("coude (monde) : "); Print(coudeMonde.p);
	std::printf("main (monde) : "); Print(mainMonde.p);
	// Verification faite a la main, sans composition : l'epaule tourne x vers -z,
	// donc le coude est en (0, 0, -0.30) ; le coude plie envoie son x sur son y,
	// qui reste y dans le monde : la main est a 0.25 au-dessus du coude.
	const V coudeAttendu = { 0, 0, -bras };
	const V mainAttendue = { 0, avantBras, -bras };
	const V e1 = Sub(coudeMonde.p, coudeAttendu), e2 = Sub(mainMonde.p, mainAttendue);
	std::printf("attendu coude : "); Print(coudeAttendu);
	std::printf("attendu main : "); Print(mainAttendue);
	std::printf("ecart coude : %.3e\n", std::sqrt(e1.x * e1.x + e1.y * e1.y + e1.z * e1.z));
	std::printf("ecart main : %.3e\n", std::sqrt(e2.x * e2.x + e2.y * e2.y + e2.z * e2.z));
	return 0;
}
```

## Résultat

```
coude (monde) : 0.0000 0.0000 -0.3000
main (monde) : 0.0000 0.2500 -0.3000
attendu coude : 0.0000 0.0000 -0.3000
attendu main : 0.0000 0.2500 -0.3000
ecart coude : 5.551e-17
ecart main : 7.850e-17
```

Vérification faite à la main, sans composition : l'épaule tournée de 90° autour de y envoie son axe x sur −z, donc le coude est en (0, 0, −0,30) ; le coude plié de 90° autour de z envoie son axe x sur y, qui reste y dans le monde, donc la main est 0,25 plus haut que le coude : (0, 0,25, −0,30). Le programme retrouve ces valeurs à 1e−16 près.
