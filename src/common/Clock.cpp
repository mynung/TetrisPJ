#include "Clock.h"

#include <chrono>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX       // <Windows.h>의 min·max 매크로가 std::min·std::max를 깨뜨리지 않게
#endif
#include <Windows.h>   // Sleep
#else
#include <unistd.h>    // usleep (macOS·Linux에서 같은 일을 하는 함수)
#endif

long long Clock::nowMs()
{
    // steady_clock: 컴퓨터 시계를 바꿔도 거꾸로 가지 않는 시계
    static const auto start = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::steady_clock::now() - start;
    return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
}

void Clock::sleepMs(int ms)
{
#ifdef _WIN32
    Sleep(static_cast<DWORD>(ms));   // Windows API: ms 동안 이 프로그램을 멈춘다 (원본 tetris.cpp와 같은 함수)
#else
    usleep(static_cast<useconds_t>(ms) * 1000);   // 마이크로초 단위
#endif
}
