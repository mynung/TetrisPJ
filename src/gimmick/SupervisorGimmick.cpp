#include "SupervisorGimmick.h"

#include <array>
#include <cstdlib>   // rand

constexpr int kBlinkHalfMs = 500;   // 예고 때 0.5초 켜짐, 0.5초 꺼짐

// 순찰 중 2단 이상 동시 출고 시 반장의 한마디
constexpr std::array<const char*, 3> kPraises = {"오, 좋아.", "그렇지.", "계속 그렇게."};   // [12주] 개수가 타입에 들어 있다

std::unique_ptr<Gimmick> SupervisorGimmick::clone() const
{
    return std::make_unique<SupervisorGimmick>();   // 자리 비움, 40초 뒤 첫 순찰부터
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
            // 40~60초를 1초 단위로 고르게 뽑는다.
            // rand()의 최댓값이 32767이라 rand() % 20001처럼 큰 수로 나누면 짧은 쪽이 더 자주 나온다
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
        m_untilArrivalMs = kWarningMs;   // 다음 update에서 예고가 시작된다 (알림·소리는 update가 낸다)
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
        line.text = "! 반장님 오신다";   // 깜빡이며 예고
    }
    else if (m_state == SupervisorState::Patrol)
    {
        const int seconds = (m_patrolLeftMs + 999) / 1000;   // 올림: 15초부터 1초까지
        line.text = "! 반장 순찰 중 " + std::to_string(seconds) + "초";
    }
    return line;   // 자리 비움이거나 깜빡임이 꺼진 순간이면 빈 줄
}
