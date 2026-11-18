#include "BoxFactory.h"

#include <stdexcept>

#include "FragileBox.h"
#include "FrozenBox.h"
#include "NormalBox.h"

namespace
{
    // 종류별 생성 함수. 함수 포인터로 표에 넣을 수 있게 템플릿 하나로 만든다.
    template <typename T>
    std::unique_ptr<Box> makeBox(ShapeType shape)
    {
        return std::make_unique<T>(shape);
    }
}

BoxFactory::BoxFactory(int stickRate, BoxMix mix)
    : m_stickRate(stickRate)
{
    if (stickRate < 0 || stickRate > 100)
    {
        throw std::invalid_argument("BoxFactory: 막대 확률은 0~100");
    }
    if (mix.normal < 0 || mix.fragile < 0 || mix.frozen < 0)
    {
        throw std::invalid_argument("BoxFactory: 박스 비율은 음수일 수 없음");
    }

    // 새 박스 종류는 여기에 한 줄 추가 (비율 값은 BoxMix에 필드를 더한다)
    m_kinds = {
        {mix.normal, &makeBox<NormalBox>},
        {mix.fragile, &makeBox<FragileBox>},
        {mix.frozen, &makeBox<FrozenBox>},
    };

    for (const KindEntry& kind : m_kinds)
    {
        m_totalWeight += kind.weight;
    }
    if (m_totalWeight <= 0)
    {
        throw std::invalid_argument("BoxFactory: 박스 비율의 합이 0");
    }
}

std::unique_ptr<Box> BoxFactory::create(std::mt19937& rng) const
{
    const ShapeType shape = pickShape(rng);

    // 0 ~ 합-1 중 하나를 뽑아, 비율 구간에 들어가는 종류를 고른다
    std::uniform_int_distribution<int> pick(0, m_totalWeight - 1);
    int roll = pick(rng);
    for (const KindEntry& kind : m_kinds)
    {
        if (roll < kind.weight)
        {
            return kind.make(shape);
        }
        roll -= kind.weight;
    }
    return m_kinds.front().make(shape);   // 도달하지 않지만, 모든 경로에서 값을 돌려주도록
}

ShapeType BoxFactory::pickShape(std::mt19937& rng) const
{
    std::uniform_int_distribution<int> percent(0, 99);
    if (percent(rng) < m_stickRate)
    {
        return ShapeType::I;
    }
    // I(0)를 뺀 나머지 6종(1~6) 중 하나 (원본: (rand() % 6) + 1)
    std::uniform_int_distribution<int> others(1, kShapeCount - 1);
    return shape::fromIndex(others(rng));
}
