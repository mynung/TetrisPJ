#pragma once
#include <memory>

#include "ClearCondition.h"

// 제한 시간 조건: 다른 조건 하나를 품고 시간 제한만 덧씌운다 (4일차)
class TimeLimitCondition : public ClearCondition
{
public:
    TimeLimitCondition(std::unique_ptr<ClearCondition> inner, int limitMs);

    bool isCleared(const StageProgress& progress) const override;
    bool isFailed(const StageProgress& progress) const override;
    std::string failReason(const StageProgress& progress) const override;
    std::string describe() const override;
    std::string bonusRule() const override;
    int targetLines() const override;
    int remainingLines(const StageProgress& progress) const override;
    bool hasTimeLimit() const override;
    int timeLeftMs(const StageProgress& progress) const override;
    int breakLimit() const override;
    int clearBonus(const StageProgress& progress) const override;

private:
    std::unique_ptr<ClearCondition> m_inner;
    int m_limitMs;
};
