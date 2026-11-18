#pragma once
#include "Gimmick.h"

// 컨베이어 가속 (3일차 30초, 4일차 45초마다).
// 정해진 간격마다 낙하 간격을 ×0.9(소수점 버림)로 줄인다. 250ms 아래로는 내려가지 않는다.
class ConveyorRushGimmick : public Gimmick
{
public:
    static constexpr std::chrono::milliseconds kMinInterval{250};

    // period가 0 이하면 std::invalid_argument
    explicit ConveyorRushGimmick(std::chrono::milliseconds period);

    void update(std::chrono::milliseconds dt, GimmickHost& host) override;
    std::optional<HudLine> hudLine() const override;   // "속도        n단계"

    int level() const { return m_level; }

private:
    std::chrono::milliseconds m_period;
    std::chrono::milliseconds m_elapsed{0};
    int m_level = 1;   // 시작이 1단계
};
