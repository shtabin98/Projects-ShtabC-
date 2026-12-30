#include <algorithm>
#include <iostream>
#include <vector>
#include <random>
#include <future>

constexpr ptrdiff_t min_s = 8;

template <typename It, typename Func>
void par_for_each(It begin, It end, Func foo)
{
	ptrdiff_t length = std::distance(begin, end);

	if (length <= min_s)
	{
		for (; begin != end; ++begin)
			foo(*begin);
		return;
	}

	auto mid = begin + length / 2;

	auto fut = std::async(std::launch::async, par_for_each<It, Func>, begin, mid, std::ref(foo));

	par_for_each(mid, end, foo);

	fut.get();
}

int main()
{
	int n{ 50 };
	std::vector<int> V1(n);

	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> distrib(1, 1000);

	for (int i = 0; i < n; i++)
	{
		V1[i] = distrib(gen);
	}

	std::cout << "До for_each:\n";
	for (int i = 0; i < n; i++)
		std::cout << V1[i] << " ";
	std::cout << std::endl;

	par_for_each(V1.begin(), V1.end(), [](int& x) {x *= 2; });

	std::cout << "После for_each:\n";
	for (int i = 0; i < n; i++)
		std::cout << V1[i] << " ";
	std::cout << std::endl;

	return 0;
}