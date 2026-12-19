#include <iostream>
#include <string>

int main()
{
	long long facteur = 0;
	long long reference = 0;
	int n = 0;
	if (!(std::cin >> facteur >> reference >> n))
	{
		return 0;
	}

	long long angleMinimal = facteur * reference;
	int tropPetites = 0;

	for (int i = 0; i < n; i++)
	{
		std::string nom;
		long long largeur = 0;
		long long distance = 0;
		std::cin >> nom >> largeur >> distance;

		long long angle = 0;
		if (distance != 0)
		{
			angle = largeur * 5700 / distance;
		}

		long long largeurMin = angleMinimal * distance / 5700;

		const char* verdict = "ASSEZ GRANDE";
		if (angle < angleMinimal)
		{
			verdict = "TROP PETITE";
			tropPetites++;
		}

		std::cout << nom << " " << angle << " " << largeurMin << " "
		          << verdict << "\n";
	}

	std::cout << "TROP PETITES " << tropPetites << "\n";
	std::cout << "MINIMUM ANGLE " << angleMinimal << "\n";
	return 0;
}
