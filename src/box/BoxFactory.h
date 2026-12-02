#pragma once
#include <memory>
#include <vector>

#include "Box.h"

// 박스 견본과 나올 비율(%)
struct BoxChance
{
    std::unique_ptr<Box> prototype;   // 견본 (모양은 쓰지 않는다)
    int percent = 0;
};

// 다음 박스를 만든다. 견본을 골라 clone시키므로 박스 클래스를 몰라도 된다
class BoxFactory
{
public:
    // stickRate: 막대가 나올 확률(%). chances: 견본과 비율 (비율 0인 견본은 버린다)
    BoxFactory(int stickRate, std::vector<BoxChance> chances);

    std::unique_ptr<Box> create() const;

    // 종류를 정해서 하나 (시연 모드 숫자 키)
    std::unique_ptr<Box> create(int kindIndex) const;

    // 나올 수 있는 박스 종류 수와 견본
    int kindCount() const { return static_cast<int>(m_chances.size()); }
    const Box& kind(int index) const;

private:
    ShapeType pickShape() const;

    int m_stickRate;
    std::vector<BoxChance> m_chances;
    int m_totalPercent = 0;
};
