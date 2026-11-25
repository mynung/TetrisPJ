#include "FragileBox.h"

FragileBox::FragileBox(ShapeType shape)
    : Box(shape)
{
}

std::string FragileBox::kindName() const
{
    return "파손주의";
}

std::string FragileBox::description() const
{
    return "Space로 2칸 이상 떨어뜨리면 깨진다. 안 깨고 출고하면 칸당 +100원";
}

Cell FragileBox::cell() const
{
    if (m_isBroken)
    {
        return Cell{CellKind::Broken, Color::DarkGray};
    }
    return Cell{CellKind::Fragile, Color::DarkRed};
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
