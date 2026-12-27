#include <iostream>
#include <mutex>
#include <atomic>

class Data
{
public:
	std::mutex m;
	
	bool boolochka{ 0 };
	int intushka{ 0 };
	float floatka{ 0.0 };
	
	void swap_l(Data& other)
	{
		m.lock();
		other.m.lock();
		
		std::swap(boolochka, other.boolochka);
		
		m.unlock();
		other.m.unlock();
	}

	void swap_sc_l(Data& other)
	{
		std::scoped_lock lock(m, other.m);
		std::swap(boolochka, other.boolochka);
	}

	void swap_uni_l(Data& other)
	{
		std::unique_lock<std::mutex> lock_1 (m, std::defer_lock);
		std::unique_lock<std::mutex> lock_2(other.m, std::defer_lock);

		std::lock(lock_1, lock_2);

		std::swap(boolochka, other.boolochka);
	}

};

int main()
{
	Data A;
	A.boolochka = false;
	Data B;
	B.boolochka = true;
	std::cout << "До обмена A = " << std::boolalpha << A.boolochka << ", B = " << std::boolalpha << B.boolochka << std::endl;

	A.swap_l(B);
	std::cout << "После обмена A = " << std::boolalpha << A.boolochka << ", B = " << std::boolalpha << B.boolochka << std::endl;

	A.swap_sc_l(B);
	std::cout << "После обмена A = " << std::boolalpha << A.boolochka << ", B = " << std::boolalpha << B.boolochka << std::endl;

	A.swap_uni_l(B);
	std::cout << "После обмена A = " << std::boolalpha << A.boolochka << ", B = " << std::boolalpha << B.boolochka << std::endl;

	return 0;
}