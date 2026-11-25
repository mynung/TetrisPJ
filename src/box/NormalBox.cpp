#include "NormalBox.h"

NormalBox::NormalBox(ShapeType shape)
    : Box(shape)
{
}

std::string NormalBox::kindName() const
{
    return "일반";
}

Cell NormalBox::cell() const
{
    return Cell{CellKind::Normal, ShapeTable::color(shape())};
}
