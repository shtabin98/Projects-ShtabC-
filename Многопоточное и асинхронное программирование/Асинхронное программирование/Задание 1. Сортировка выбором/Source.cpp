#include <algorithm>
#include <chrono>
#include <exception>
#include <future>
#include <iostream>
#include <numeric>
#include <thread>
#include <vector>
#include <random>

void find_number(std::vector<int>::iterator begin,
	std::vector<int>::iterator end,
	std::promise<int> pr)
{
	auto min_it = std::min_element(begin, end);
	pr.set_value(std::distance(begin, min_it));
}

int main()
{
	int n{50};
	std::vector<int> V1(n);
	
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> distrib(1, 1000);

	for (int i = 0; i < n; i++)
	{
		V1[i] = distrib(gen);
	}
	
	for (int i = 0; i < n - 1; i++)
	{
		std::promise<int> pr;
		std::future<int> fut = pr.get_future();

		std::thread T1(find_number, V1.begin() + i, V1.end(), std::move(pr));
		int ind = fut.get();
		T1.join();

		std::swap(V1[i], V1[i + ind]);
	}
	
	for (int i = 0; i < n; i++)
		std::cout << V1[i] << " ";
	std::cout << std::endl;

	return 0;
}