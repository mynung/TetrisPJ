#pragma once
#include <chrono>

// 장면이 "지난번 tick() 이후 몇 ms가 지났나"를 재는 도구.
// 원본은 Sleep(15)와 프레임 카운터(i % speed)로 시간을 셌기 때문에 PC 성능에 따라 속도가 달라졌다.
// 실제 시간으로 재면 프레임 간격이 흔들려도 낙하 속도·타이머가 같다.
class FrameTimer
{
public:
    using Clock = std::chrono::steady_clock;

    // 처음 부르면 0ms. 그 뒤로는 직전 tick() 이후 지난 시간.
    // 디버거로 멈췄다 오는 등 한 번에 너무 크게 지나면 kMaxStep으로 잘라서
    // 박스가 한꺼번에 여러 칸 떨어지거나 타이머가 확 줄어드는 일을 막는다.
    std::chrono::milliseconds tick()
    {
        const Clock::time_point now = Clock::now();
        if (!m_started)
        {
            m_started = true;
            m_last = now;
            return std::chrono::milliseconds{0};
        }

        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - m_last);
        if (elapsed > kMaxStep)
        {
            m_last = now;
            return kMaxStep;
        }
        // m_last = now가 아니라 잘린 만큼만 더한다: 1ms 미만 나머지가 다음 프레임으로 넘어가 누적 오차가 없다
        m_last += elapsed;
        return elapsed;
    }

    // 다음 tick()을 다시 0부터 시작한다 (장면에 다시 들어왔을 때 등)
    void reset()
    {
        m_started = false;
    }

private:
    static constexpr std::chrono::milliseconds kMaxStep{100};

    Clock::time_point m_last{};
    bool m_started = false;
};
