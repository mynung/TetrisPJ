#include "BoxFactory.h"

#include <cstdlib>     // rand
#include <stdexcept>

#include "FragileBox.h"
#include "FrozenBox.h"
#include "HeavyBox.h"
#include "NormalBox.h"

BoxFactory::BoxFactory(int stickRate, BoxMix mix, int thawMs)
    : m_stickRate(stickRate)
    , m_mix(mix)
    , m_thawMs(thawMs)
{
    if (stickRate < 0 || stickRate > 100)
    {
        throw std::invalid_argument("BoxFactory: 막대 확률은 0~100");
    }
    if (mix.normal < 0 || mix.fragile < 0 || mix.frozen < 0 || mix.heavy < 0)
    {
        throw std::invalid_argument("BoxFactory: 박스 비율은 음수일 수 없음");
    }
    if (mix.normal + mix.fragile + mix.frozen + mix.heavy <= 0)
    {
        throw std::invalid_argument("BoxFactory: 박스 비율의 합이 0");
    }
    if (thawMs < 0)
    {
        throw std::invalid_argument("BoxFactory: 냉동 박스가 녹는 시간은 음수일 수 없음");
    }
}

std::unique_ptr<Box> BoxFactory::create() const
{
    const ShapeType shape = pickShape();
    return makeBox(pickKind(), shape);
}

std::vector<BoxKind> BoxFactory::kinds() const
{
    std::vector<BoxKind> result;
    if (m_mix.normal > 0)
    {
        result.push_back(BoxKind::Normal);
    }
    if (m_mix.fragile > 0)
    {
        result.push_back(BoxKind::Fragile);
    }
    if (m_mix.frozen > 0)
    {
        result.push_back(BoxKind::Frozen);
    }
    if (m_mix.heavy > 0)
    {
        result.push_back(BoxKind::Heavy);
    }
    return result;
}

ShapeType BoxFactory::pickShape() const
{
    if (rand() % 100 < m_stickRate)
    {
        return ShapeType::I;
    }
    // I(0)를 뺀 나머지 6종(1~6) 중 하나 (원본: (rand() % 6) + 1)
    return static_cast<ShapeType>(rand() % (kShapeCount - 1) + 1);
}

BoxKind BoxFactory::pickKind() const
{
    // 0 ~ 합-1 중 하나를 뽑아, 비율 구간에 들어가는 종류를 고른다
    // 예) {60, 15, 15, 10}: 0~59 일반, 60~74 파손주의, 75~89 냉동, 90~99 중량
    int roll = rand() % (m_mix.normal + m_mix.fragile + m_mix.frozen + m_mix.heavy);
    if (roll < m_mix.normal)
    {
        return BoxKind::Normal;
    }
    roll -= m_mix.normal;
    if (roll < m_mix.fragile)
    {
        return BoxKind::Fragile;
    }
    roll -= m_mix.fragile;
    if (roll < m_mix.frozen)
    {
        return BoxKind::Frozen;
    }
    return BoxKind::Heavy;
}

std::unique_ptr<Box> BoxFactory::makeBox(BoxKind kind, ShapeType shape) const
{
    switch (kind)
    {
    case BoxKind::Fragile:
        return std::make_unique<FragileBox>(shape);
    case BoxKind::Frozen:
        return std::make_unique<FrozenBox>(shape, m_thawMs);
    case BoxKind::Heavy:
        return std::make_unique<HeavyBox>(shape);
    case BoxKind::Normal:
        break;
    }
    return std::make_unique<NormalBox>(shape);
}
