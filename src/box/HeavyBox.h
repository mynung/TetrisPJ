#pragma once
#include "Box.h"

// 중량 박스 ▩ (3일차부터).
// 1. 돌릴 수 없다 (↑를 눌러도 그대로).
// 2. Space로 2칸 이상 떨어뜨리면 충격으로 바로 붙어 있는 박스들이 ▒(파손된 박스)가 된다.
//    어떤 칸이 깨지는지는 게임판이 알기 때문에, 박스는 "세게 떨어졌다(Crush)"는 사건만 알린다.
class HeavyBox : public Box
{
public:
    static constexpr int kCrushDistance = 2;   // 이만큼 이상 한 번에 떨어지면 주변을 누른다

    explicit HeavyBox(ShapeType shape);

    std::string kindName() const override;
    std::string description() const override;
    Cell cell() const override;                       // ▩ 어두운 노랑
    LandingEvent onHardDrop(int distance) override;   // 2칸 이상이면 Crush
    bool canRotate() const override;                  // false
};
