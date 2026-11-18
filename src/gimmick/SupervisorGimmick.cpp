#include "SupervisorGimmick.h"

#include <array>
#include <string_view>

namespace
{
    constexpr std::chrono::milliseconds kBlinkPeriod{1000};   // 예고 때 1초 간격 깜빡임

    // 순찰 중 2단 이상 동시 출고 시 반장의 한마디 (기획안 대사)
    constexpr std::array<std::string_view, 3> kPraises{"오, 좋아.", "그렇지.", "계속 그렇게."};
}

void SupervisorGimmick::update(std::chrono::milliseconds dt, GimmickHost& host)
{
    m_blink += dt;

    switch (m_state)
    {
    case State::Away:
        m_untilArrival -= dt;
        if (m_untilArrival <= kWarning)
        {
            m_state = State::Warning;
            m_blink = std::chrono::milliseconds{0};
            host.notify("반장님 오신다!", Color::Yellow);
            host.playSound(Sfx::Supervisor);
        }
        break;

    case State::Warning:
        m_untilArrival -= dt;
        if (m_untilArrival.count() <= 0)
        {
            m_state = State::Patrol;
            m_patrolLeft = kPatrol;
            host.notify("반장 순찰 시작! 실적 2배", Color::Yellow);
        }
        break;

    case State::Patrol:
        m_patrolLeft -= dt;
        if (m_patrolLeft.count() <= 0)
        {
            m_state = State::Away;
            std::uniform_int_distribution<long long> gap(kMinGap.count(), kMaxGap.count());
            m_untilArrival = std::chrono::milliseconds{gap(host.random())};
            host.notify("반장님이 지나가셨다.", Color::Gray);
        }
        break;
    }
}

void SupervisorGimmick::onLinesCleared(int lines, GimmickHost& host)
{
    if (m_state != State::Patrol || lines < 2)
    {
        return;
    }
    std::uniform_int_distribution<std::size_t> pick(0, kPraises.size() - 1);
    host.notify("[박 반장] " + std::string(kPraises[pick(host.random())]), Color::Yellow);
}

int SupervisorGimmick::scoreMultiplier() const
{
    return m_state == State::Patrol ? kMultiplier : 1;
}

std::optional<HudLine> SupervisorGimmick::hudLine() const
{
    switch (m_state)
    {
    case State::Away:
        return std::nullopt;

    case State::Warning:
        // 1초 간격으로 켜졌다 꺼졌다
        if ((m_blink / (kBlinkPeriod / 2)) % 2 == 0)
        {
            return HudLine{"! 반장님 오신다", Color::Yellow};
        }
        return std::nullopt;

    case State::Patrol:
    {
        const long long seconds = (m_patrolLeft.count() + 999) / 1000;   // 올림: 15초부터 1초까지
        return HudLine{"! 반장 순찰 중 " + std::to_string(seconds) + "초", Color::Yellow};
    }
    }
    return std::nullopt;
}
