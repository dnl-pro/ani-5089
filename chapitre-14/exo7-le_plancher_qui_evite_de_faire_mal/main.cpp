#include <iostream>
#include <string>

int main()
{
	long long minimale = 0;
	int n = 0;
	if (!(std::cin >> minimale >> n))
	{
		return 0;
	}

	int planchers = 0;
	int dangereux = 0;

	for (int i = 0; i < n; i++)
	{
		std::string nom;
		long long distance = 0;
		std::cin >> nom >> distance;

		long long retenue = distance > minimale ? distance : minimale;
		long long gainAvec = 0;
		if (retenue != 0)
		{
			gainAvec = minimale * 1000 / retenue;
		}

		bool infini = (distance == 0);
		long long gainSans = 0;
		if (!infini)
		{
			gainSans = minimale * 1000 / distance;
		}

		bool plancher = distance < minimale;
		if (plancher)
		{
			planchers++;
		}
		if (infini || gainSans >= 10000)
		{
			dangereux++;
		}

		std::cout << nom << " " << gainAvec << " ";
		if (infini)
		{
			std::cout << "INFINI";
		}
		else
		{
			std::cout << gainSans;
		}
		std::cout << " " << (plancher ? "PLANCHER" : "OK") << "\n";
	}

	std::cout << "PLANCHERS " << planchers << "\n";
	std::cout << "DANGEREUX " << dangereux << "\n";
	return 0;
}
