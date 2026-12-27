#include <iostream>
#include <set>
#include <string>

int main()
{
    std::string moi;
    int n = 0;
    std::cin >> moi >> n;

    std::set<std::string> vus;
    int mesPaquets = 0;

    for (int i = 0; i < n; ++i)
    {
        std::string expediteur;
        std::cin >> expediteur;

        // Le filtre sur son propre identifiant passe avant tout autre test.
        if (expediteur == moi)
        {
            std::cout << expediteur << " MOI\n";
            ++mesPaquets;
        }
        else if (vus.insert(expediteur).second)
        {
            std::cout << expediteur << " DESSINE\n";
        }
        else
        {
            std::cout << expediteur << " DEJA VU\n";
        }
    }

    int participants = static_cast<int>(vus.size());
    std::cout << "PARTICIPANTS " << participants << "\n";
    std::cout << "CUBES " << participants * 3 << "\n";
    std::cout << "MES PAQUETS " << mesPaquets << "\n";
    return 0;
}
