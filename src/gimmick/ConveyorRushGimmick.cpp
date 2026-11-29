#include "ConveyorRushGimmick.h"

#include <stdexcept>

#include "../render/TextUtil.h"

ConveyorRushGimmick::ConveyorRushGimmick(int periodMs)
    : m_periodMs(periodMs)
{
    if (periodMs <= 0)
    {
        throw std::invalid_argument("ConveyorRushGimmick: 가속 간격은 0보다 커야 한다");
    }
}

std::unique_ptr<Gimmick> ConveyorRushGimmick::clone() const
{
    return std::make_unique<ConveyorRushGimmick>(m_periodMs);   // 같은 간격, 1단계부터
}

void ConveyorRushGimmick::update(int dtMs, GimmickHost& host)
{
    m_elapsedMs += dtMs;
    while (m_elapsedMs >= m_periodMs)
    {
        m_elapsedMs -= m_periodMs;
        speedUp(host);
    }
}

void ConveyorRushGimmick::triggerNow(GimmickHost& host)
{
    m_elapsedMs = 0;
    speedUp(host);
}

void ConveyorRushGimmick::speedUp(GimmickHost& host)
{
    // 정수 나눗셈이라 소수점은 버려진다 (×0.9, 소수점 버림)
    int faster = host.dropIntervalMs() * 9 / 10;
    if (faster < kMinIntervalMs)
    {
        faster = kMinIntervalMs;
    }
    if (faster < host.dropIntervalMs())
    {
        host.setDropIntervalMs(faster);
        ++m_level;
        host.notify("컨베이어 속도 UP!", Color::Yellow);
        host.playSound(Sfx::SpeedUp);
    }
}

std::string ConveyorRushGimmick::name() const
{
    return "컨베이어 가속";
}

std::string ConveyorRushGimmick::description() const
{
    return std::to_string(m_periodMs / 1000) + "초마다 박스가 더 빨리 내려온다";
}

HudLine ConveyorRushGimmick::hudLine() const
{
    HudLine line;
    line.text = TextUtil::padRight("컨베이어 속도", 16) + TextUtil::padLeft(std::to_string(m_level) + "단계", 10);
    return line;
}
