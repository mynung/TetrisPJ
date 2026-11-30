#pragma once
#include "Clock.h"

// 장면이 "지난번 tick() 이후 몇 ms가 지났나"를 재는 도구.
// 원본은 Sleep(15)와 프레임 카운터(i % speed)로 시간을 셌기 때문에 PC 성능에 따라 속도가 달라졌다.
// 실제 시간으로 재면 프레임 간격이 흔들려도 낙하 속도·타이머가 같다.
class FrameTimer
{
public:
    // 한 번에 이보다 많이 지나면 잘라 낸다 (디버거로 멈췄다 와도 박스가 한꺼번에 떨어지지 않게)
    static constexpr int kMaxStepMs = 100;

    // 처음 부르면 0, 그 뒤로는 직전 tick() 이후 지난 시간(ms)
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

    // 다음 tick()을 다시 0부터 시작한다 (장면에 다시 들어왔을 때 등)
    void reset() { m_isStarted = false; }

private:
    long long m_last = 0;
    bool m_isStarted = false;
};
