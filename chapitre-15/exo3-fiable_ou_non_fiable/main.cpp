#include <iostream>
#include <string>

int main()
{
    int n = 0;
    std::cin >> n;

    int fautes = 0;
    int correctes = 0;

    for (int i = 0; i < n; ++i)
    {
        std::string donnee;
        std::string canal;
        std::cin >> donnee >> canal;

        bool fiable = (canal == "FIABLE");

        if (donnee == "POSE_TETE" || donnee == "POSE_MAINS")
        {
            if (fiable)
            {
                std::cout << donnee << " ETAT TROP CHER\n";
                ++fautes;
            }
            else
            {
                std::cout << donnee << " ETAT OK\n";
                ++correctes;
            }
        }
        else if (donnee == "OBJET_PRIS" || donnee == "MUR_POSE" || donnee == "ARRIVEE")
        {
            if (fiable)
            {
                std::cout << donnee << " EVENEMENT OK\n";
                ++correctes;
            }
            else
            {
                std::cout << donnee << " EVENEMENT PERDU UN JOUR\n";
                ++fautes;
            }
        }
        else
        {
            std::cout << donnee << " INCONNUE INCONNU\n";
        }
    }

    std::cout << "FAUTES " << fautes << "\n";
    std::cout << "CORRECTES " << correctes << "\n";
    return 0;
}
