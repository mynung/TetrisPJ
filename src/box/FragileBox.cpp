#include "FragileBox.h"

FragileBox::FragileBox(ShapeType shape)
    : Box(shape)
{
}

std::string_view FragileBox::kindName() const
{
    return "파손주의";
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
