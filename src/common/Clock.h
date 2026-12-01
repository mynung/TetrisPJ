#pragma once

// 시간 재기·기다리기를 한곳에 모은 클래스.
// 실제 시간을 재는 표준 기능(<chrono>, <thread>)은 Clock.cpp 안에서만 쓰고,
// 나머지 코드는 모두 "밀리초(int)" 숫자만 다룬다.
class Clock
{
public:
    // 프로그램이 시작된 뒤 지난 시간 (밀리초)
    static long long nowMs();

    // ms만큼 기다린다 (원본의 Sleep(15)와 같은 역할. Windows·macOS 모두 동작)
    static void sleepMs(int ms);
};
