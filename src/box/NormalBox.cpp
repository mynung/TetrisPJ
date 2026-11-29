#include "NormalBox.h"

NormalBox::NormalBox(ShapeType shape)
    : Box(shape)
{
}

std::unique_ptr<Box> NormalBox::clone(ShapeType shape) const
{
    return std::make_unique<NormalBox>(shape);
}

std::string NormalBox::kindName() const
{
    return "일반";
}

std::string NormalBox::description() const
{
    return "평범한 택배. 빈틈없이 쌓기만 하면 된다";
}

Cell NormalBox::cell() const
{
    return Cell{CellKind::Normal, ShapeTable::color(shape()), "■"};
}
