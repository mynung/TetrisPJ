#pragma once
#include "Box.h"

// 파손주의 박스 ▣ (2일차부터).
// 하드드롭(Space)으로 kBreakDistance칸 이상 떨어뜨리면 깨져서 ▒(파손된 박스)로 고정된다.
// ↓ 키나 자연 낙하로 놓으면 깨지지 않는다.
class FragileBox : public Box
{
public:
    static constexpr int kBreakDistance = 2;   // 이만큼 이상 한 번에 떨어지면 깨진다

    explicit FragileBox(ShapeType shape);

    std::unique_ptr<Box> clone(ShapeType shape) const override;   // 새 박스는 안 깨진 상태로
    std::string kindName() const override;
    std::string description() const override;
    Cell cell() const override;                       // 깨지기 전 ▣ 어두운 빨강, 깨진 뒤 ▒
    LandingEvent onHardDrop(int distance) override;   // kBreakDistance칸 이상이면 깨지고 Broken

private:
    bool m_isBroken = false;
};
