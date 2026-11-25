#include "Clock.h"

#include <chrono>
#include <thread>

long long Clock::nowMs()
{
    // steady_clock: 컴퓨터 시계를 바꿔도 거꾸로 가지 않는 시계
    static const auto start = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::steady_clock::now() - start;
    return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
}

void Clock::sleepMs(int ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}
