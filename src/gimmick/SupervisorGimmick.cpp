#include "SupervisorGimmick.h"

#include <cstdlib>   // rand

static const int kBlinkHalfMs = 500;   // 예고 때 0.5초 켜짐, 0.5초 꺼짐

// 순찰 중 2단 이상 동시 출고 시 반장의 한마디 (기획안 대사)
static const char* const kPraises[] = {"오, 좋아.", "그렇지.", "계속 그렇게."};
static const int kPraiseCount = 3;

std::unique_ptr<Gimmick> SupervisorGimmick::clone() const
{
    return std::make_unique<SupervisorGimmick>();   // 자리 비움, 40초 뒤 첫 순찰부터
}

void SupervisorGimmick::update(int dtMs, GimmickHost& host)
{
    m_blinkMs += dtMs;

    switch (m_state)
    {
    case State::Away:
        m_untilArrivalMs -= dtMs;
        if (m_untilArrivalMs <= kWarningMs)
        {
            m_state = State::Warning;
            m_blinkMs = 0;
            host.notify("반장님 오신다!", Color::Yellow);
            host.playSound(Sfx::Supervisor);
        }
        break;

    case State::Warning:
        m_untilArrivalMs -= dtMs;
        if (m_untilArrivalMs <= 0)
        {
            m_state = State::Patrol;
            m_patrolLeftMs = kPatrolMs;
            host.notify("반장 순찰 시작! 실적 2배", Color::Yellow);
        }
        break;

    case State::Patrol:
        m_patrolLeftMs -= dtMs;
        if (m_patrolLeftMs <= 0)
        {
            m_state = State::Away;
            m_untilArrivalMs = kMinGapMs + rand() % (kMaxGapMs - kMinGapMs + 1);   // 40~60초 뒤
            host.notify("반장님이 지나가셨다.", Color::Gray);
        }
        break;
    }
}

void SupervisorGimmick::onLinesCleared(int lines, GimmickHost& host)
{
    if (m_state == State::Patrol && lines >= 2)
    {
        host.notify(std::string("[박 반장] ") + kPraises[rand() % kPraiseCount], Color::Yellow);
    }
}

int SupervisorGimmick::payMultiplier() const
{
    return m_state == State::Patrol ? kMultiplier : 1;
}

std::string SupervisorGimmick::name() const
{
    return "반장 순찰";
}

std::string SupervisorGimmick::description() const
{
    return "순찰 " + std::to_string(kPatrolMs / 1000) + "초 동안 출고 수당 2배, 파손 감점도 2배";
}

HudLine SupervisorGimmick::hudLine() const
{
    HudLine line;
    line.color = Color::Yellow;
    if (m_state == State::Warning && (m_blinkMs / kBlinkHalfMs) % 2 == 0)
    {
        line.text = "! 반장님 오신다";   // 깜빡이며 예고
    }
    else if (m_state == State::Patrol)
    {
        const int seconds = (m_patrolLeftMs + 999) / 1000;   // 올림: 15초부터 1초까지
        line.text = "! 반장 순찰 중 " + std::to_string(seconds) + "초";
    }
    return line;   // 자리 비움이거나 깜빡임이 꺼진 순간이면 빈 줄
}
