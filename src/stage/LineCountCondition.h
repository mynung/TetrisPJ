#pragma once
#include "ClearCondition.h"

// N단을 출고하면 클리어 (1~3일차). 기준 시간보다 빨리 끝내면 조기 완료 수당
class LineCountCondition : public ClearCondition
{
public:
    // parTimeMs가 0이면 조기 완료 수당이 없다
    explicit LineCountCondition(int targetLines, int parTimeMs = 0);

    bool isCleared(const StageProgress& progress) const override;
    std::string describe() const override;
    std::string bonusRule() const override;
    int targetLines() const override;
    int remainingLines(const StageProgress& progress) const override;
    int clearBonus(const StageProgress& progress) const override;

private:
    int m_targetLines;
    int m_parTimeMs;
};
