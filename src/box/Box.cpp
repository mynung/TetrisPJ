#include "Box.h"

#include <stdexcept>

Box::Box(ShapeType shape)
    : m_shape(shape)
{
}

void Box::setRotation(int rotation)
{
    if (rotation < 0 || rotation >= kRotationCount)
    {
        throw std::out_of_range("Box::setRotation: 회전 상태는 0~3");
    }
    m_rotation = rotation;
}

std::vector<Point> Box::cellsAt(Point origin) const
{
    return cellsAt(origin, m_rotation);
}

std::vector<Point> Box::cellsAt(Point origin, int rotation) const
{
    std::vector<Point> result;
    for (const Point& offset : ShapeTable::cells(m_shape, rotation))
    {
        result.push_back(origin + offset);
    }
    return result;
}

LandingEvent Box::onHardDrop(int /*distance*/)
{
    return LandingEvent::None;
}

bool Box::canRotate() const
{
    return true;
}
