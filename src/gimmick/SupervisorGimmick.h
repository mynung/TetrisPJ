#pragma once
#include "Gimmick.h"

// 반장 순찰 (3일차).
// 시작 40초 뒤 첫 순찰, 순찰이 끝나면 40~60초(무작위) 뒤 다시 온다. 오기 3초 전에 예고한다.
// 순찰 15초 동안은 줄 삭제 점수와 파손 감점이 모두 2배가 된다 (보너스는 그대로).
//
// 상태가 셋(자리 비움 → 예고 → 순찰)이고 시간이 지나면 다음 상태로 넘어가는 상태 기계다.
class SupervisorGimmick : public Gimmick
{
public:
    static constexpr std::chrono::milliseconds kFirstArrival{40000};
    static constexpr std::chrono::milliseconds kWarning{3000};
    static constexpr std::chrono::milliseconds kPatrol{15000};
    static constexpr std::chrono::milliseconds kMinGap{40000};
    static constexpr std::chrono::milliseconds kMaxGap{60000};
    static constexpr int kMultiplier = 2;

    void update(std::chrono::milliseconds dt, GimmickHost& host) override;
    void onLinesCleared(int lines, GimmickHost& host) override;   // 순찰 중 2단 이상이면 반장의 한마디
    int scoreMultiplier() const override;                          // 순찰 중 2, 아니면 1
    std::optional<HudLine> hudLine() const override;

    bool isPatrolling() const { return m_state == State::Patrol; }

private:
    enum class State
    {
        Away,      // 자리 비움
        Warning,   // 곧 온다 (3초 전부터)
        Patrol     // 순찰 중
    };

    State m_state = State::Away;
    std::chrono::milliseconds m_untilArrival = kFirstArrival;   // 순찰 시작까지 남은 시간
    std::chrono::milliseconds m_patrolLeft{0};                  // 순찰이 끝날 때까지 남은 시간
    std::chrono::milliseconds m_blink{0};                       // 예고 깜빡임용 시계
};
