#include <iostream>
#include <string>

int main()
{
	int n = 0;
	if (!(std::cin >> n))
	{
		return 0;
	}

	int confortables = 0;
	int tropPres = 0;

	for (int i = 0; i < n; i++)
	{
		std::string nom;
		long long distance = 0;
		long long caracteres = 0;
		std::cin >> nom >> distance >> caracteres;

		const char* verdict = "OK";
		if (distance < 750)
		{
			verdict = "TROP PRES";
			tropPres++;
		}
		else if (distance > 3000)
		{
			verdict = "TROP LOIN";
		}
		else if (caracteres > 100)
		{
			verdict = "TROP DENSE";
		}
		else
		{
			confortables++;
		}

		std::cout << nom << " " << verdict << "\n";
	}

	std::cout << "CONFORTABLES " << confortables << "\n";
	std::cout << "TROP PRES " << tropPres << "\n";
	return 0;
}
