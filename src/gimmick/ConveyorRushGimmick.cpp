#include "ConveyorRushGimmick.h"

#include <algorithm>
#include <stdexcept>

#include "../render/TextUtil.h"

ConveyorRushGimmick::ConveyorRushGimmick(std::chrono::milliseconds period)
    : m_period(period)
{
    if (period.count() <= 0)
    {
        throw std::invalid_argument("ConveyorRushGimmick: 가속 간격은 0보다 커야 한다");
    }
}

void ConveyorRushGimmick::update(std::chrono::milliseconds dt, GimmickHost& host)
{
    m_elapsed += dt;
    while (m_elapsed >= m_period)
    {
        m_elapsed -= m_period;

        // 정수 나눗셈이라 소수점은 버려진다 (기획안: ×0.9, 소수점 버림)
        const std::chrono::milliseconds faster = std::max(kMinInterval, host.dropInterval() * 9 / 10);
        if (faster < host.dropInterval())
        {
            host.setDropInterval(faster);
            ++m_level;
            host.notify("컨베이어 속도 UP!", Color::Yellow);
            host.playSound(Sfx::SpeedUp);
        }
    }
}

std::optional<HudLine> ConveyorRushGimmick::hudLine() const
{
    return HudLine{text::padRight("속도", 10) + text::padLeft(std::to_string(m_level) + "단계", 10), Color::Gray};
}
