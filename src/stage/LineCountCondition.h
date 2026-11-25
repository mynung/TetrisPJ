#pragma once
#include "ClearCondition.h"

// "N단을 출고하면 클리어" 조건 (1~3일차). 원본 STAGE::clear_line에 해당한다.
// 기준 시간(parTimeMs)을 주면, 그보다 빨리 끝냈을 때 남은 1초당 조기 완료 수당을 준다.
// → 같은 단 수를 채워도 빨리 끝낸 사람이 일당을 더 받는다.
class LineCountCondition : public ClearCondition
{
public:
    // 목표 단 수가 1 미만이거나 기준 시간이 음수면 std::invalid_argument
    // parTimeMs가 0이면 조기 완료 수당이 없다.
    // explicit: LineCountCondition c = 20; 같은 의도치 않은 암시적 변환을 막는다.
    explicit LineCountCondition(int targetLines, int parTimeMs = 0);

    bool isCleared(const StageProgress& progress) const override;
    std::string describe() const override;     // "15단 적재"
    std::string bonusRule() const override;    // "3분 30초 안에 끝내면 남은 1초당 200원"
    int targetLines() const override;
    int remainingLines(const StageProgress& progress) const override;
    int clearBonus(const StageProgress& progress) const override;   // (기준 시간 - 걸린 시간)초 × 200원

private:
    int m_targetLines;
    int m_parTimeMs;
};
