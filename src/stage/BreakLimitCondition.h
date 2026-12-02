#pragma once
#include <memory>

#include "ClearCondition.h"

// 파손 한도 조건: 다른 조건 하나를 품고 파손 한도만 덧붙인다 (3, 4일차)
class BreakLimitCondition : public ClearCondition
{
public:
    BreakLimitCondition(std::unique_ptr<ClearCondition> inner, int maxBreaks);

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
    int m_maxBreaks;
};
