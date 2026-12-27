#include <cstdlib>
#include <iostream>
#include <vector>

int main()
{
    long long images = 0;
    int n = 0;
    std::cin >> images >> n;

    std::vector<long long> positions(n);
    for (int i = 0; i < n; ++i)
    {
        std::cin >> positions[i];
    }

    long long numero = 0;
    long long saut = 0;

    for (int s = 0; s + 1 < n; ++s)
    {
        long long depart = positions[s];
        long long arrivee = positions[s + 1];

        long long ecart = std::llabs(arrivee - depart);
        if (ecart > saut)
        {
            saut = ecart;
        }

        for (long long i = 0; i < images; ++i)
        {
            long long fraction = i * 1000 / images;
            long long position = depart + (arrivee - depart) * i / images;
            std::cout << numero << " " << fraction << " " << position << "\n";
            ++numero;
        }
    }

    // Ligne finale : n'appartient a aucun segment, affichee une seule fois.
    if (n > 0)
    {
        std::cout << numero << " 1000 " << positions[n - 1] << "\n";
        ++numero;
    }

    std::cout << "IMAGES " << numero << "\n";
    std::cout << "SAUT " << saut << "\n";
    return 0;
}
