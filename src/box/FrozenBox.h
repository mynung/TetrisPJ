#pragma once
#include "Box.h"

// 냉동 박스 ▤. 한 줄에 모아 출고하면 보너스, thawMs 안에 못 내보내면 녹는다
class FrozenBox : public Box
{
public:
    // thawMs: 녹을 때까지 걸리는 시간 (0이면 안 녹는다)
    FrozenBox(ShapeType shape, int thawMs);

    std::unique_ptr<Box> clone(ShapeType shape) const override;
    std::string kindName() const override;
    std::string description() const override;
    Cell cell() const override;

private:
    int m_thawMs;
};
