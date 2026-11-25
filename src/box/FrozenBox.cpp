#include "FrozenBox.h"

#include <stdexcept>

FrozenBox::FrozenBox(ShapeType shape, int thawMs)
    : Box(shape)
    , m_thawMs(thawMs)
{
    if (thawMs < 0)
    {
        throw std::invalid_argument("FrozenBox: 녹는 시간은 음수일 수 없다");
    }
}

std::string FrozenBox::kindName() const
{
    return "냉동";
}

std::string FrozenBox::description() const
{
    const std::string bundle = "한 줄에 4칸 이상 모아 출고하면 +1,500원";
    if (m_thawMs == 0)
    {
        return bundle;
    }
    return std::to_string(m_thawMs / 1000) + "초 안에 출고 못 하면 녹아서 파손. " + bundle;
}

Cell FrozenBox::cell() const
{
    return Cell{CellKind::Frozen, Color::DarkSkyBlue, m_thawMs};
}
