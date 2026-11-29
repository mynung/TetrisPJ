#include "BoxFactory.h"

#include <cstdlib>     // rand
#include <stdexcept>

BoxFactory::BoxFactory(int stickRate, std::vector<BoxChance> chances)
    : m_stickRate(stickRate)
{
    if (stickRate < 0 || stickRate > 100)
    {
        throw std::invalid_argument("BoxFactory: 막대 확률은 0~100");
    }
    for (BoxChance& chance : chances)
    {
        if (!chance.prototype)
        {
            throw std::invalid_argument("BoxFactory: 비어 있는 박스 견본");
        }
        if (chance.percent < 0)
        {
            throw std::invalid_argument("BoxFactory: 박스 비율은 음수일 수 없음");
        }
        if (chance.percent > 0)
        {
            m_totalPercent += chance.percent;
            m_chances.push_back(std::move(chance));   // 견본의 소유권을 공장으로 옮긴다
        }
    }
    if (m_totalPercent <= 0)
    {
        throw std::invalid_argument("BoxFactory: 박스 비율의 합이 0");
    }
}

std::unique_ptr<Box> BoxFactory::create() const
{
    const ShapeType shape = pickShape();

    // 0 ~ 합-1 중 하나를 뽑아 비율 구간에 들어가는 견본을 고른다
    // 예) 일반 70, 파손주의 15, 냉동 15: 0~69 일반, 70~84 파손주의, 85~99 냉동
    int roll = rand() % m_totalPercent;
    for (const BoxChance& chance : m_chances)
    {
        if (roll < chance.percent)
        {
            return chance.prototype->clone(shape);   // 어떤 클래스인지 몰라도 같은 종류가 만들어진다
        }
        roll -= chance.percent;
    }
    return m_chances.back().prototype->clone(shape);   // roll < 합이라 여기 오지 않지만, 모든 경로가 값을 돌려주게
}

std::unique_ptr<Box> BoxFactory::create(int kindIndex) const
{
    return kind(kindIndex).clone(pickShape());
}

const Box& BoxFactory::kind(int index) const
{
    if (index < 0 || index >= kindCount())
    {
        throw std::out_of_range("BoxFactory::kind: 없는 박스 종류 번호");
    }
    return *m_chances[static_cast<std::size_t>(index)].prototype;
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
