#pragma once

// 시간 재기, 기다리기
class Clock
{
public:
    // 처음 부른 뒤 지난 시간 (ms)
    static long long nowMs();

    // ms만큼 기다린다
    static void sleepMs(int ms);
};
