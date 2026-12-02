#pragma once
#include "Box.h"

// 파손주의 박스 ▣. Space로 kBreakDistance칸 이상 떨어뜨리면 깨진다
class FragileBox : public Box
{
public:
    static constexpr int kBreakDistance = 2;

    explicit FragileBox(ShapeType shape);

    std::unique_ptr<Box> clone(ShapeType shape) const override;
    std::string kindName() const override;
    std::string description() const override;
    Cell cell() const override;
    LandingEvent onHardDrop(int distance) override;

private:
    bool m_isBroken = false;
};
