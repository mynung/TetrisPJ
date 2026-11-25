#include "FrozenBox.h"

FrozenBox::FrozenBox(ShapeType shape)
    : Box(shape)
{
}

std::string FrozenBox::kindName() const
{
    return "냉동";
}

Cell FrozenBox::cell() const
{
    return Cell{CellKind::Frozen, Color::DarkSkyBlue};
}
