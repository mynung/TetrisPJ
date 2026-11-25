#include "BoxFactory.h"

#include <cstdlib>     // rand
#include <stdexcept>

#include "FragileBox.h"
#include "FrozenBox.h"
#include "NormalBox.h"

BoxFactory::BoxFactory(int stickRate, BoxMix mix)
    : m_stickRate(stickRate)
    , m_mix(mix)
{
    if (stickRate < 0 || stickRate > 100)
    {
        throw std::invalid_argument("BoxFactory: 막대 확률은 0~100");
    }
    if (mix.normal < 0 || mix.fragile < 0 || mix.frozen < 0)
    {
        throw std::invalid_argument("BoxFactory: 박스 비율은 음수일 수 없음");
    }
    if (mix.normal + mix.fragile + mix.frozen <= 0)
    {
        throw std::invalid_argument("BoxFactory: 박스 비율의 합이 0");
    }
}

std::unique_ptr<Box> BoxFactory::create() const
{
    const ShapeType shape = pickShape();
    return makeBox(pickKind(), shape);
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
    // 예) {70, 15, 15}: 0~69 일반, 70~84 파손주의, 85~99 냉동
    int roll = rand() % (m_mix.normal + m_mix.fragile + m_mix.frozen);
    if (roll < m_mix.normal)
    {
        return BoxKind::Normal;
    }
    roll -= m_mix.normal;
    if (roll < m_mix.fragile)
    {
        return BoxKind::Fragile;
    }
    return BoxKind::Frozen;
}

std::unique_ptr<Box> BoxFactory::makeBox(BoxKind kind, ShapeType shape)
{
    switch (kind)
    {
    case BoxKind::Fragile:
        return std::make_unique<FragileBox>(shape);
    case BoxKind::Frozen:
        return std::make_unique<FrozenBox>(shape);
    case BoxKind::Normal:
        break;
    }
    return std::make_unique<NormalBox>(shape);
}
