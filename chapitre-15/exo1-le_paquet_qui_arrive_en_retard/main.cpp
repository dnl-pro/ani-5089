#include <iostream>
#include <map>
#include <string>

int main()
{
    int n = 0;
    std::cin >> n;

    std::map<std::string, long long> dernier;
    int appliques = 0;
    int jetes = 0;

    for (int i = 1; i <= n; ++i)
    {
        std::string expediteur;
        long long numero = 0;
        std::cin >> expediteur >> numero;

        long long& d = dernier[expediteur]; // vaut 0 au premier paquet
        bool applique = numero > d;
        if (applique)
        {
            d = numero;
            ++appliques;
        }
        else
        {
            ++jetes;
        }
        std::cout << i << " " << expediteur << " " << numero
                  << (applique ? " APPLIQUE" : " JETE") << "\n";
    }

    std::cout << "APPLIQUES " << appliques << "\n";
    std::cout << "JETES " << jetes << "\n";
    return 0;
}
