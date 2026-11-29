#pragma once
#include "Gimmick.h"

// 반장 순찰의 상태. 시간이 지나면 자리 비움 → 예고 → 순찰 → 자리 비움 … 으로 넘어간다
enum class SupervisorState
{
    Away,      // 자리 비움
    Warning,   // 곧 온다 (3초 전부터)
    Patrol     // 순찰 중
};

// 반장 순찰 (3일차).
// 시작 40초 뒤 첫 순찰, 순찰이 끝나면 40~60초(1초 단위 무작위) 뒤 다시 온다. 오기 3초 전에 예고한다.
// 순찰 15초 동안은 출고 수당과 파손 감점이 모두 2배가 된다 (안전 적재·냉동 묶음 보너스는 그대로).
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
    void onLinesCleared(int lines, GimmickHost& host) override;   // 순찰 중 2단 이상이면 반장의 한마디
    void triggerNow(GimmickHost& host) override;                  // 자리 비움이면 바로 예고부터 (3초 뒤 순찰)
    int payMultiplier() const override;                          // 순찰 중 2, 아니면 1
    HudLine hudLine() const override;

    bool isPatrolling() const { return m_state == SupervisorState::Patrol; }

private:
    SupervisorState m_state = SupervisorState::Away;
    int m_untilArrivalMs = kFirstArrivalMs;   // 순찰 시작까지 남은 시간
    int m_patrolLeftMs = 0;                   // 순찰이 끝날 때까지 남은 시간
    int m_blinkMs = 0;                        // 예고 깜빡임용 시계
};
