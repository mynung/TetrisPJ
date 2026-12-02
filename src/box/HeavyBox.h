#pragma once
#include "Box.h"

// 중량 박스 ▩. 돌릴 수 없고, 세게 떨어뜨리면 붙은 박스를 깨뜨린다
class HeavyBox : public Box
{
public:
    static constexpr int kCrushDistance = 2;

    explicit HeavyBox(ShapeType shape);

    std::unique_ptr<Box> clone(ShapeType shape) const override;
    std::string kindName() const override;
    std::string description() const override;
    Cell cell() const override;
    LandingEvent onHardDrop(int distance) override;
    bool canRotate() const override;
};
