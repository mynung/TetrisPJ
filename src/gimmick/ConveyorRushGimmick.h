#pragma once
#include "Gimmick.h"

// 컨베이어 가속: 정해진 간격마다 낙하 간격을 ×0.9로 줄인다
class ConveyorRushGimmick : public Gimmick
{
public:
    static constexpr int kMinIntervalMs = 250;

    explicit ConveyorRushGimmick(int periodMs);

    std::unique_ptr<Gimmick> clone() const override;
    std::string name() const override;
    std::string description() const override;
    void update(int dtMs, GimmickHost& host) override;
    void triggerNow(GimmickHost& host) override;   // 바로 한 단계 가속 (시연 키)
    HudLine hudLine() const override;

    int level() const { return m_level; }

private:
    void speedUp(GimmickHost& host);

    int m_periodMs;
    int m_elapsedMs = 0;
    int m_level = 1;
};
