#pragma once
#include "Clock.h"

// 직전 tick() 이후 지난 시간(ms)을 잰다
class FrameTimer
{
public:
    // 한 번에 이보다 많이 지나면 잘라 낸다 (디버거로 멈췄을 때 등)
    static constexpr int kMaxStepMs = 100;

    int tick()
    {
        const long long now = Clock::nowMs();
        if (!m_isStarted)
        {
            m_isStarted = true;
            m_last = now;
            return 0;
        }
        const long long elapsed = now - m_last;
        m_last = now;
        return elapsed > kMaxStepMs ? kMaxStepMs : static_cast<int>(elapsed);
    }

    // 다음 tick()을 0부터
    void reset() { m_isStarted = false; }

private:
    long long m_last = 0;
    bool m_isStarted = false;
};
