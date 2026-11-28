#include <iostream>
#include <string>

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }

    bool session = false;
    bool exigences = false;
    bool device = false;
    bool complet = false;
    long long fautes = 0;
    int repli = 0;

    for (long long i = 1; i <= n; ++i) {
        std::string geste;
        if (!(std::cin >> geste)) {
            break;
        }

        std::string verdict = "OK";
        if (geste == "SESSION") {
            if (session) {
                verdict = "DEJA CREEE";
            } else {
                session = true;
            }
        } else if (geste == "EXIGENCES") {
            if (!session) {
                verdict = "PAS DE SESSION";
            } else {
                exigences = true;
            }
        } else if (geste == "DEVICE") {
            if (device) {
                verdict = "DEJA CREE";
            } else if (!session) {
                verdict = "SANS SESSION";
            } else if (!exigences) {
                // Le seul cas de faute qui change l'etat : le peripherique
                // existe, et il est incomplet.
                device = true;
                complet = false;
                verdict = "EXIGENCES IGNOREES";
            } else {
                device = true;
                complet = true;
            }
        } else if (geste == "LIER") {
            if (!device) {
                verdict = "PAS DE DEVICE";
            } else if (!complet) {
                verdict = "LIAISON ECHOUE";
                repli = 1;
            }
        }

        if (verdict != "OK") {
            ++fautes;
        }
        std::cout << i << ' ' << geste << ' ' << verdict << '\n';
    }
    std::cout << "FAUTES " << fautes << '\n';
    std::cout << "REPLI " << repli << '\n';
    return 0;
}
