#pragma once
#include "Gimmick.h"

// 컨베이어 가속 (3일차 30초, 4일차 45초마다).
// 정해진 간격마다 낙하 간격을 ×0.9(소수점 버림)로 줄인다. 250ms 아래로는 내려가지 않는다.
class ConveyorRushGimmick : public Gimmick
{
public:
    static const int kMinIntervalMs = 250;

    // periodMs가 0 이하면 std::invalid_argument
    explicit ConveyorRushGimmick(int periodMs);

    std::unique_ptr<Gimmick> clone() const override;
    std::string name() const override;
    std::string description() const override;   // "30초마다 박스가 빨리 내려온다"
    void update(int dtMs, GimmickHost& host) override;
    HudLine hudLine() const override;   // "컨베이어 속도      n단계"

    int level() const { return m_level; }

private:
    int m_periodMs;
    int m_elapsedMs = 0;
    int m_level = 1;   // 시작이 1단계
};
