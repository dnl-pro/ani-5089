#include <cstdio>

#include "actions.h"

int main() {
    SystemeActions systeme;
    systeme.Declarer("saisir", 0);	// liee a la cle 0
    systeme.Declarer("tirer", 1);	// liee a la cle 1
    systeme.Declarer("avancer", -1); // liee a rien

    // Six images. La cle 0 est tenue de la deuxieme a la quatrieme image,
    // la cle 1 est enfoncee aux images 5 et 6.
    const bool cle0[6] = { false, true, true, true, false, false };
    const bool cle1[6] = { false, false, false, false, true, true };

    std::printf("%-6s", "image");
    for (int i = 0; i < systeme.Nombre(); ++i) {
        if (i + 1 < systeme.Nombre()) {
            std::printf(" | %-15s", systeme.Nom(i));
        } else {
            std::printf(" | %s", systeme.Nom(i));
        }
    }
    std::printf("\n%-6s", "");
    for (int i = 0; i < systeme.Nombre(); ++i) {
        if (i + 1 < systeme.Nombre()) {
            std::printf(" | %-5s %-4s %-4s", "cour.", "mod.", "act.");
        } else {
            std::printf(" | %-5s %-4s %s", "cour.", "mod.", "act.");
        }
    }
    std::printf("\n");

    for (int image = 0; image < 6; ++image) {
        const bool cles[2] = { cle0[image], cle1[image] };
        systeme.Synchroniser(cles, 2);

        std::printf("%-6d", image + 1);
        for (int i = 0; i < systeme.Nombre(); ++i) {
            const EtatAction& e = systeme.Etat(i);
            if (i + 1 < systeme.Nombre()) {
                std::printf(" | %-5d %-4d %-4d", e.courant ? 1 : 0, e.modifie ? 1 : 0,
                            e.actif ? 1 : 0);
            } else {
                std::printf(" | %-5d %-4d %d", e.courant ? 1 : 0, e.modifie ? 1 : 0,
                            e.actif ? 1 : 0);
            }
        }
        std::printf("\n");
    }
    return 0;
}
