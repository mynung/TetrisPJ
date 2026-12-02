#pragma once
#include "Gimmick.h"

// 반장 순찰 상태 (자리 비움 → 예고 → 순찰)
enum class SupervisorState
{
    Away,
    Warning,   // 곧 온다 (3초 전)
    Patrol
};

// 반장 순찰: 40~60초마다 15초 동안 출고 수당과 파손 감점이 2배
class SupervisorGimmick : public Gimmick
{
public:
    static constexpr int kFirstArrivalMs = 40000;
    static constexpr int kWarningMs = 3000;
    static constexpr int kPatrolMs = 15000;
    static constexpr int kMinGapMs = 40000;
    static constexpr int kMaxGapMs = 60000;
    static constexpr int kMultiplier = 2;

    std::unique_ptr<Gimmick> clone() const override;
    std::string name() const override;
    std::string description() const override;
    void update(int dtMs, GimmickHost& host) override;
    void onLinesCleared(int lines, GimmickHost& host) override;
    void triggerNow(GimmickHost& host) override;
    int payMultiplier() const override;
    HudLine hudLine() const override;

    bool isPatrolling() const { return m_state == SupervisorState::Patrol; }

private:
    SupervisorState m_state = SupervisorState::Away;
    int m_untilArrivalMs = kFirstArrivalMs;
    int m_patrolLeftMs = 0;
    int m_blinkMs = 0;
};
