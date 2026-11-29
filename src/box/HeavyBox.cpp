#include "HeavyBox.h"

HeavyBox::HeavyBox(ShapeType shape)
    : Box(shape)
{
}

std::unique_ptr<Box> HeavyBox::clone(ShapeType shape) const
{
    return std::make_unique<HeavyBox>(shape);
}

std::string HeavyBox::kindName() const
{
    return "중량";
}

std::string HeavyBox::description() const
{
    return "돌릴 수 없다. Space로 " + std::to_string(kCrushDistance) + "칸 이상 떨어뜨리면 바로 붙은 박스가 찌그러져 파손";
}

Cell HeavyBox::cell() const
{
    return Cell{CellKind::Heavy, Color::DarkYellow, "▩"};
}

LandingEvent HeavyBox::onHardDrop(int distance)
{
    return distance >= kCrushDistance ? LandingEvent::Crush : LandingEvent::None;
}

bool HeavyBox::canRotate() const
{
    return false;
}
