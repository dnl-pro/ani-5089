#include <iostream>
#include <string>

int main()
{
    long long octetsPose = 0;
    long long posesParPersonne = 0;
    long long entete = 0;
    int n = 0;
    std::cin >> octetsPose >> posesParPersonne >> entete >> n;

    // Le poids d'une personne par envoi ne depend pas du cas : calcule une seule fois.
    const long long poids = octetsPose * posesParPersonne + entete;

    long long maximum = 0;
    long long minimum = 0;

    for (int i = 0; i < n; ++i)
    {
        std::string nom;
        long long personnes = 0;
        long long cadence = 0;
        std::cin >> nom >> personnes >> cadence;

        long long debit = poids * personnes * cadence;
        long long centiemes = debit * 100 / 1024; // on multiplie avant de diviser

        if (i == 0 || debit > maximum)
        {
            maximum = debit;
        }
        if (i == 0 || debit < minimum)
        {
            minimum = debit;
        }

        std::cout << nom << " " << poids << " " << debit << " " << centiemes << "\n";
    }

    long long rapport = 0;
    if (n > 0 && minimum != 0)
    {
        rapport = maximum * 100 / minimum;
    }

    std::cout << "MAXIMUM " << maximum << "\n";
    std::cout << "RAPPORT " << rapport << "\n";
    return 0;
}
