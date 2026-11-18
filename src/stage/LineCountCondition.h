#pragma once
#include "ClearCondition.h"

// "N단을 출고하면 클리어" 조건 (1~3일차). 원본 STAGE::clear_line에 해당한다.
class LineCountCondition : public ClearCondition
{
public:
    // 목표 단 수가 1 미만이면 std::invalid_argument
    // explicit: LineCountCondition c = 20; 같은 의도치 않은 암시적 변환을 막는다.
    explicit LineCountCondition(int targetLines);

    bool isCleared(const StageProgress& progress) const override;
    int targetLines() const override;
    int remainingLines(const StageProgress& progress) const override;

private:
    int m_targetLines;
};
