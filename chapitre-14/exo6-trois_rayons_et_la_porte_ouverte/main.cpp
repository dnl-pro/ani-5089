#include <iostream>
#include <string>

int main()
{
	int n = 0;
	if (!(std::cin >> n))
	{
		return 0;
	}

	int partiels = 0;
	int sauts = 0;

	for (int i = 0; i < n; i++)
	{
		std::string nom;
		int centre = 0;
		int haut = 0;
		int cote = 0;
		long long volume = 0;
		std::cin >> nom >> centre >> haut >> cote >> volume;

		int bloques = centre + haut + cote;
		long long occlusion = bloques * 1000 / 3;
		long long volumeResultant = volume * (1000 - occlusion) / 1000;
		long long occlusionUnRayon = (centre != 0) ? 1000 : 0;

		const char* verdict = "PARTIEL";
		if (bloques == 0)
		{
			verdict = "LIBRE";
		}
		else if (bloques == 3)
		{
			verdict = "OCCLUS";
		}
		else
		{
			partiels++;
		}

		long long ecart = occlusionUnRayon - occlusion;
		if (ecart < 0)
		{
			ecart = -ecart;
		}
		if (ecart > 333)
		{
			sauts++;
		}

		std::cout << nom << " " << occlusion << " " << volumeResultant << " "
		          << occlusionUnRayon << " " << verdict << "\n";
	}

	std::cout << "PARTIELS " << partiels << "\n";
	std::cout << "SAUTS " << sauts << "\n";
	return 0;
}
