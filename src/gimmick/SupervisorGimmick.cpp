#include "SupervisorGimmick.h"

#include <array>
#include <cstdlib>

constexpr int kBlinkHalfMs = 500;   // 깜빡임 반 주기

// 순찰 중 2단 이상 출고하면 반장의 한마디
constexpr std::array<const char*, 3> kPraises = {"오, 좋아.", "그렇지.", "계속 그렇게."};   // [12주] std::array

std::unique_ptr<Gimmick> SupervisorGimmick::clone() const
{
    return std::make_unique<SupervisorGimmick>();
}

void SupervisorGimmick::update(int dtMs, GimmickHost& host)
{
    m_blinkMs += dtMs;

    switch (m_state)
    {
    case SupervisorState::Away:
        m_untilArrivalMs -= dtMs;
        if (m_untilArrivalMs <= kWarningMs)
        {
            m_state = SupervisorState::Warning;
            m_blinkMs = 0;
            host.notify("반장님 오신다!", Color::Yellow);
            host.playSound(Sfx::Supervisor);
        }
        break;

    case SupervisorState::Warning:
        m_untilArrivalMs -= dtMs;
        if (m_untilArrivalMs <= 0)
        {
            m_state = SupervisorState::Patrol;
            m_patrolLeftMs = kPatrolMs;
            host.notify("반장 순찰 시작! 실적 " + std::to_string(kMultiplier) + "배", Color::Yellow);
        }
        break;

    case SupervisorState::Patrol:
        m_patrolLeftMs -= dtMs;
        if (m_patrolLeftMs <= 0)
        {
            m_state = SupervisorState::Away;
            // 40~60초를 1초 단위로 뽑는다 (rand() % 큰 수는 치우친다)
            const int gapSeconds = (kMaxGapMs - kMinGapMs) / 1000;
            m_untilArrivalMs = kMinGapMs + (rand() % (gapSeconds + 1)) * 1000;
            host.notify("반장님이 지나가셨다.", Color::Gray);
        }
        break;
    }
}

void SupervisorGimmick::onLinesCleared(int lines, GimmickHost& host)
{
    if (m_state == SupervisorState::Patrol && lines >= 2)
    {
        host.notify(std::string("[박 반장] ") + kPraises[rand() % kPraises.size()], Color::Yellow);
    }
}

void SupervisorGimmick::triggerNow(GimmickHost& /*host*/)
{
    if (m_state == SupervisorState::Away)
    {
        m_untilArrivalMs = kWarningMs;
    }
}

int SupervisorGimmick::payMultiplier() const
{
    return m_state == SupervisorState::Patrol ? kMultiplier : 1;
}

std::string SupervisorGimmick::name() const
{
    return "반장 순찰";
}

std::string SupervisorGimmick::description() const
{
    const std::string times = std::to_string(kMultiplier) + "배";
    return "순찰 " + std::to_string(kPatrolMs / 1000) + "초 동안 출고 수당 " + times + ", 파손 감점도 " + times;
}

HudLine SupervisorGimmick::hudLine() const
{
    HudLine line;
    line.color = Color::Yellow;
    if (m_state == SupervisorState::Warning && (m_blinkMs / kBlinkHalfMs) % 2 == 0)
    {
        line.text = "! 반장님 오신다";
    }
    else if (m_state == SupervisorState::Patrol)
    {
        const int seconds = (m_patrolLeftMs + 999) / 1000;   // 올림
        line.text = "! 반장 순찰 중 " + std::to_string(seconds) + "초";
    }
    return line;
}
