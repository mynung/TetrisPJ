#pragma once
#include "ClearCondition.h"

// "N줄을 지우면 클리어" 조건. 원본 STAGE::clear_line에 해당한다.
class LineCountCondition : public ClearCondition
{
public:
    // 목표 줄 수가 1 미만이면 std::invalid_argument를 던진다.
    // explicit: LineCountCondition c = 20; 같은 의도치 않은 암시적 변환을 막는다.
    explicit LineCountCondition(int targetLines);

    bool isCleared(const StageProgress& progress) const override;
    std::string_view label() const override;
    int remaining(const StageProgress& progress) const override;

private:
    int m_targetLines;
};
