#pragma once
#include "Box.h"

// 파손주의 박스 ▣ (2일차부터).
// 하드드롭으로 2칸 이상 떨어뜨리면 깨져서 ▒(파손된 박스)로 고정된다.
// ↓ 키나 자연 낙하로 놓으면 깨지지 않는다.
class FragileBox : public Box
{
public:
    // 이만큼 이상 한 번에 떨어지면 깨진다
    static constexpr int kBreakDistance = 2;

    explicit FragileBox(ShapeType shape);

    std::string kindName() const override;
    std::string description() const override;
    Cell cell() const override;                       // 깨지기 전 ▣ 어두운 빨강, 깨진 뒤 ▒ 어두운 회색
    LandingEvent onHardDrop(int distance) override;   // 2칸 이상이면 깨지고 Broken

    bool isBroken() const { return m_isBroken; }

private:
    bool m_isBroken = false;
};
