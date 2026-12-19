#include <iostream>
#include <string>

int main()
{
	long long densite = 0;
	int n = 0;
	if (!(std::cin >> densite >> n))
	{
		return 0;
	}

	int lisibles = 0;
	int illisibles = 0;

	for (int i = 0; i < n; i++)
	{
		std::string nom;
		long long hauteur = 0;
		long long distance = 0;
		std::cin >> nom >> hauteur >> distance;

		long long angle = 0;
		long long pixels = 0;
		long long hauteurMin = 0;

		if (distance != 0)
		{
			angle = hauteur * 5700 / distance;
			pixels = densite * angle / 100;
			hauteurMin = distance / 57;
		}

		const char* verdict = "ILLISIBLE";
		if (pixels >= 20)
		{
			verdict = "LISIBLE";
			lisibles++;
		}
		else if (pixels >= 10)
		{
			verdict = "PENIBLE";
		}
		else
		{
			illisibles++;
		}

		std::cout << nom << " " << angle << " " << pixels << " "
		          << hauteurMin << " " << verdict << "\n";
	}

	std::cout << "LISIBLES " << lisibles << "\n";
	std::cout << "ILLISIBLES " << illisibles << "\n";
	return 0;
}
