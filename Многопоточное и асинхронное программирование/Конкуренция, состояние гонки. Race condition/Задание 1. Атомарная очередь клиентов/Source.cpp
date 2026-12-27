#include <iostream>
#include <chrono>
#include <thread>
#include <atomic>

int max_c_count{};
std::atomic_int c_count{};
std::atomic_bool c_end{ false };

void func_client(int m_c)
{
	for (int i = 0; i < m_c; i++)
	{
		++c_count;
		std::cout << "Клиентов: " << c_count << std::endl;
		std::this_thread::sleep_for(std::chrono::milliseconds(1000));
	}
	c_end = true;
}

void func_oper()
{
	while (!c_end || c_count > 0)
	{
		if (c_count > 0)
		{
			--c_count;
			std::cout << "Работает оператор! Клиентов: " << c_count << std::endl;
		}
		std::this_thread::sleep_for(std::chrono::milliseconds(2000));
	}
}

int main()
{
	std::cout << "Введите колличество клиентов в очереди: ";
	std::cin >> max_c_count;

	std::thread t1(func_client, max_c_count);
	std::thread t2(func_oper);

	t1.join();
	t2.join();

	return 0;
}