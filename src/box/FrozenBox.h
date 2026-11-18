#pragma once
#include "Box.h"

// 냉동 박스 ▤ (2일차부터).
// 동작은 일반 박스와 같고, 한 줄에 ▤ 칸이 4개 이상인 채로 지워지면 "냉동 묶음 출고" 보너스가 붙는다.
// 보너스 판정은 고정된 칸 종류(CellKind::Frozen)를 보고 ScoreKeeper가 한다.
class FrozenBox : public Box
{
public:
    explicit FrozenBox(ShapeType shape);

    std::string_view kindName() const override;
    Cell cell() const override;
};
