#include "FrozenBox.h"

#include <stdexcept>

#include "../play/PayKeeper.h"   // 냉동 묶음 기준·보너스 (설명 문장에 쓴다)
#include "../render/TextUtil.h"

FrozenBox::FrozenBox(ShapeType shape, int thawMs)
    : Box(shape)
    , m_thawMs(thawMs)
{
    if (thawMs < 0)
    {
        throw std::invalid_argument("FrozenBox: 녹는 시간은 음수일 수 없다");
    }
}

std::unique_ptr<Box> FrozenBox::clone(ShapeType shape) const
{
    return std::make_unique<FrozenBox>(shape, m_thawMs);
}

std::string FrozenBox::kindName() const
{
    return "냉동";
}

std::string FrozenBox::description() const
{
    const std::string bundle = "한 줄에 " + std::to_string(PayKeeper::kFrozenBundleMinCells) + "칸 이상 모아 출고하면 +"
        + TextUtil::won(PayKeeper::kFrozenBundleBonus);
    if (m_thawMs == 0)
    {
        return bundle;
    }
    return std::to_string(m_thawMs / 1000) + "초 안에 출고 못 하면 녹아서 파손(곧 녹으면 깜빡인다). " + bundle;
}

Cell FrozenBox::cell() const
{
    return Cell{CellKind::Frozen, Color::DarkSkyBlue, "▤", m_thawMs};
}
