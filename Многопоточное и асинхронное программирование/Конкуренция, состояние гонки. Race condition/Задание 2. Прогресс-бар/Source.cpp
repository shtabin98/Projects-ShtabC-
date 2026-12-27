#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <windows.h>

// ===== Параметры задания =====
constexpr int kThreads = 5;   // количество потоков
constexpr int kBarLength = 10;  // длина прогресс-бара в символах
constexpr int kStepMs = 50;  // пауза между символами, мс
constexpr int kTopRow = 2;   // первая строка вывода (0 и 1 — под шапку)

class Console
{
public:
    static void SetPosition(int x, int y)
    {
        SetConsoleCursorPosition(GetStdHandle(STD_OUTPUT_HANDLE),
            COORD{ static_cast<SHORT>(x), static_cast<SHORT>(y) });
    }
    static void SetColor(WORD attr)
    {
        SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), attr);
    }
};

std::mutex g_consoleMutex; // защита вывода в консоль

// Рисует одну строку: префикс + бар + процент либо итоговый «хвост»
void drawRow(int row, const std::string& prefix, int filled,
    const std::string& tail = "")
{
    std::ostringstream line;
    line << prefix << '[';
    for (int i = 0; i < kBarLength; ++i)
        line << (i < filled ? '#' : '.');
    line << "] ";
    if (tail.empty())
        line << std::setw(3) << (filled * 100 / kBarLength) << '%';
    else
        line << tail;

    // дополняем пробелами, чтобы стереть остаток прошлой более длинной строки
    std::string s = line.str();
    if (s.size() < 100) s.append(100 - s.size(), ' ');

    std::lock_guard<std::mutex> lock(g_consoleMutex);
    Console::SetPosition(0, row);
    std::cout << s << std::flush;
}

void calculation(int index)
{
    const int row = kTopRow + index;

    std::ostringstream ps;
    ps << "Поток " << index << " (id: "
        << std::setw(6) << std::this_thread::get_id() << ")  ";
    const std::string prefix = ps.str();

    const auto start = std::chrono::steady_clock::now();

    for (int step = 0; step <= kBarLength; ++step)
    {
        drawRow(row, prefix, step);
        std::this_thread::sleep_for(std::chrono::milliseconds(kStepMs));
    }

    const auto finish = std::chrono::steady_clock::now();
    const double seconds = std::chrono::duration<double>(finish - start).count();

    std::ostringstream tail;
    tail << "готово, время: " << std::fixed << std::setprecision(2)
        << seconds << " с";
    drawRow(row, prefix, kBarLength, tail.str());
}

int main()
{
    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int i = 0; i < kThreads; ++i)
        threads.emplace_back(calculation, i);

    for (auto& t : threads)
        t.join();

    Console::SetPosition(0, kTopRow + kThreads);
    std::cout << "Все потоки завершили работу." << std::endl;
    return 0;
}