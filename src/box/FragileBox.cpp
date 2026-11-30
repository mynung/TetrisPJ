#include "FragileBox.h"

#include "../play/PayKeeper.h"   // 안전 적재 단가 (설명 문장에 쓴다)
#include "../render/TextUtil.h"

FragileBox::FragileBox(ShapeType shape)
    : Box(shape)
{
}

std::unique_ptr<Box> FragileBox::clone(ShapeType shape) const
{
    return std::make_unique<FragileBox>(shape);
}

std::string FragileBox::kindName() const
{
    return "파손주의";
}

std::string FragileBox::description() const
{
    // 숫자는 규칙 상수에서 가져온다 → 밸런싱으로 값을 바꿔도 설명이 따라간다
    return "Space로 " + std::to_string(kBreakDistance) + "칸 이상 떨어뜨리면 깨진다. 안 깨고 출고하면 칸당 +"
        + TextUtil::won(PayKeeper::kSafeLoadPerCell);
}

Cell FragileBox::cell() const
{
    if (m_isBroken)
    {
        return brokenCell();
    }
    return Cell{CellKind::Fragile, Color::DarkRed, "▣"};
}

LandingEvent FragileBox::onHardDrop(int distance)
{
    if (m_isBroken || distance < kBreakDistance)
    {
        return LandingEvent::None;
    }
    m_isBroken = true;
    return LandingEvent::Broken;
}
