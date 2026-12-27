#include <iostream>
#include <string>
#include <vector>

struct Hote
{
    std::string nom;
    bool vu = false;
    long long dernier = 0;
};

int main()
{
    long long peremption = 0;
    int h = 0;
    std::cin >> peremption >> h;

    std::vector<Hote> hotes(h);
    for (int i = 0; i < h; ++i)
    {
        std::cin >> hotes[i].nom;
    }

    int b = 0;
    std::cin >> b;
    for (int i = 0; i < b; ++i)
    {
        long long instant = 0;
        std::string nom;
        std::cin >> instant >> nom;
        for (Hote& hote : hotes)
        {
            if (hote.nom == nom)
            {
                hote.vu = true;
                hote.dernier = instant; // la derniere recue remplace la precedente
                break;
            }
        }
        // hote non declare : balise ignoree
    }

    long long maintenant = 0;
    std::cin >> maintenant;

    int visibles = 0;
    int perdus = 0;
    for (const Hote& hote : hotes)
    {
        if (!hote.vu)
        {
            std::cout << hote.nom << " JAMAIS VU\n";
            continue;
        }
        long long age = maintenant - hote.dernier;
        bool visible = age <= peremption;
        if (visible)
        {
            ++visibles;
        }
        else
        {
            ++perdus;
        }
        std::cout << hote.nom << " " << hote.dernier << " " << age
                  << (visible ? " VISIBLE" : " PERDU") << "\n";
    }

    std::cout << "VISIBLES " << visibles << "\n";
    std::cout << "PERDUS " << perdus << "\n";
    return 0;
}
