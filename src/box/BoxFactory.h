#pragma once
#include <memory>
#include <random>
#include <vector>

#include "Box.h"

// 박스 종류 비율. 예) {70, 15, 15} → 일반 70%, 파손주의 15%, 냉동 15%
struct BoxMix
{
    int normal = 100;
    int fragile = 0;
    int frozen = 0;
};

// 컨베이어에서 다음 박스를 만들어 내는 곳 (원본 make_new_block).
// 모양과 종류를 따로 뽑는다: 모양은 막대 확률(stick rate)로, 종류는 BoxMix 비율로.
//
// 종류별 생성 함수를 표(m_kinds)로 들고 있어서, 새 박스 종류를 추가할 때는
// 이 표에 한 줄을 넣으면 되고 create()의 뽑기 코드는 고치지 않는다.
class BoxFactory
{
public:
    // stickRate: 막대(I)가 나올 확률(%, 0~100). 막대가 아니면 나머지 6종 중 하나가 균등하게 나온다.
    // 값이 범위 밖이거나 비율이 음수, 비율 합이 0이면 std::invalid_argument
    BoxFactory(int stickRate, BoxMix mix);

    // 새 박스 하나
    std::unique_ptr<Box> create(std::mt19937& rng) const;

    // 모양만 뽑는다 (타이틀 장식 박스 등)
    ShapeType pickShape(std::mt19937& rng) const;

private:
    using MakeBox = std::unique_ptr<Box> (*)(ShapeType);   // 모양을 받아 박스를 만드는 함수

    struct KindEntry
    {
        int weight;
        MakeBox make;
    };

    int m_stickRate;
    std::vector<KindEntry> m_kinds;
    int m_totalWeight = 0;
};
