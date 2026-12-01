#include "HeavyBox.h"

HeavyBox::HeavyBox(ShapeType shape)
    : Box(shape)
{
}

std::string HeavyBox::kindName() const
{
    return "중량";
}

std::string HeavyBox::description() const
{
    return "회전 불가. Space로 세게 떨어뜨리면 붙어 있는 박스가 파손된다";
}

Cell HeavyBox::cell() const
{
    return Cell{CellKind::Heavy, Color::DarkYellow, 0};
}

LandingEvent HeavyBox::onHardDrop(int distance)
{
    return distance >= kCrushDistance ? LandingEvent::Crush : LandingEvent::None;
}

bool HeavyBox::canRotate() const
{
    return false;
}
