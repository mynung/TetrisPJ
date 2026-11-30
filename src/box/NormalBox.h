#pragma once
#include "Box.h"

// 일반 박스 ■. 모양마다 원본과 같은 색을 쓴다.
class NormalBox : public Box
{
public:
    explicit NormalBox(ShapeType shape);

    std::unique_ptr<Box> clone(ShapeType shape) const override;
    std::string kindName() const override;
    std::string description() const override;
    Cell cell() const override;
};
