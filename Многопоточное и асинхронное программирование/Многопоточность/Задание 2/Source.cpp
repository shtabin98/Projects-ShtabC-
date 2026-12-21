#include <iostream>
#include <chrono>
#include <thread>
#include <vector>
#include <random>
#include <iomanip>

int64_t sumRange(const std::vector<int>& v1, const std::vector<int>& v2,
    size_t begin, size_t end)
{
    int64_t localSum = 0;
    for (size_t i = begin; i < end; ++i)
        localSum += v1[i] + v2[i];
    return localSum;
}

void pre_data(std::vector<int>& v1, std::vector<int>& v2)
{
    std::mt19937 gen(std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 10);
    std::generate(v1.begin(), v1.end(), [&]() { return dist(gen); });
    std::generate(v2.begin(), v2.end(), [&]() { return dist(gen); });
}

std::pair<double, int64_t> summary(int n, int num_thr)
{
    std::vector<int> v1(n);
    std::vector<int> v2(n);
    pre_data(v1, v2);

    auto start = std::chrono::high_resolution_clock::now();

    std::vector<int64_t> partial(num_thr, 0);
    std::vector<std::thread> threads;
    threads.reserve(num_thr);

    size_t chunk = n / num_thr;

    for (int t = 0; t < num_thr; ++t)
    {
        size_t begin = t * chunk;
        size_t end = (t == num_thr - 1) ? n : begin + chunk;

        threads.emplace_back([&, t, begin, end]()
            {
                partial[t] = sumRange(v1, v2, begin, end);
            });
    }

    for (auto& th : threads)   
        th.join();

    int64_t sum = 0;
    for (auto p : partial)
        sum += p;

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> time = end - start;
    return { time.count(), sum };
}

int main()
{
    std::cout << "Количество аппаратных ядер - "
        << std::thread::hardware_concurrency() << std::endl;

    const std::vector<int> size = { 1'000, 10'000, 100'000, 1'000'000 };
    const std::vector<int> num_thr = { 1, 2, 4, 8, 16 };

    std::cout << std::left << std::setw(7) << std::right;
    for (int t : size)
        std::cout << " " << std::setw(12) << std::to_string(t);
    std::cout << "\n";

    std::cout << std::fixed << std::setprecision(4);

    int64_t referenceSum = 0;
    for (int n : num_thr)
    {
        std::cout << std::left << n << " потоков" << std::right;
        for (int t : size)
        {
            auto [time, sum] = summary(t, n);
            std::cout << std::setw(12) << time;
        }
        std::cout << "\n";
    }

    return 0;
}
