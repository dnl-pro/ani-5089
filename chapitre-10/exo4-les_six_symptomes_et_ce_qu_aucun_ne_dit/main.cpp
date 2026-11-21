#include <iostream>
#include <string>

static const char* cause(const std::string& symptome) {
    if (symptome == "BLOQUE_AU_WAIT") return "FIN DE TRAME";
    if (symptome == "PAS_DE_REPRISE") return "FIN SANS RENDU";
    if (symptome == "OEIL_NOIR") return "CHAINE MANQUANTE";
    if (symptome == "TREMBLEMENT") return "MAUVAIS INSTANT";
    if (symptome == "CORRECTION_DE_TRAVERS") return "POSE FRAICHE";
    if (symptome == "SCENE_DECALEE") return "MAUVAIS ESPACE";
    return nullptr;
}

int main() {
    long long n = 0;
    if (!(std::cin >> n)) {
        return 0;
    }
    long long diagnostiques = 0;
    long long inconnus = 0;
    for (long long i = 0; i < n; ++i) {
        std::string symptome;
        if (!(std::cin >> symptome)) {
            break;
        }
        const char* c = cause(symptome);
        if (c != nullptr) {
            std::cout << symptome << ' ' << c << '\n';
            ++diagnostiques;
        } else {
            std::cout << symptome << " INCONNU" << '\n';
            ++inconnus;
        }
    }
    std::cout << "DIAGNOSTIQUES " << diagnostiques << '\n';
    std::cout << "INCONNUS " << inconnus << '\n';
    return 0;
}
