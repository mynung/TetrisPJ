#pragma once
#include <memory>

#include "Box.h"

// 박스 종류 비율. 예) {70, 15, 15} → 일반 70%, 파손주의 15%, 냉동 15%
struct BoxMix
{
    int normal = 100;
    int fragile = 0;
    int frozen = 0;
};

// 박스 종류 (BoxFactory가 어떤 클래스로 만들지 고를 때 쓴다)
enum class BoxKind
{
    Normal,
    Fragile,
    Frozen
};

// 컨베이어에서 다음 박스를 만들어 내는 곳 (원본 make_new_block).
// 모양과 종류를 따로 뽑는다: 모양은 막대 확률(stick rate)로, 종류는 BoxMix 비율로.
// 난수는 원본과 같은 rand()를 쓴다 (srand는 게임 시작 때 한 번).
//
// 새 박스 종류를 추가할 때: Box를 상속한 클래스 + BoxKind 값 + makeBox의 case + BoxMix 비율 한 칸
class BoxFactory
{
public:
    // stickRate: 막대(I)가 나올 확률(%, 0~100). 막대가 아니면 나머지 6종 중 하나가 균등하게 나온다.
    // 값이 범위 밖이거나 비율이 음수, 비율 합이 0이면 std::invalid_argument
    BoxFactory(int stickRate, BoxMix mix);

    // 새 박스 하나
    std::unique_ptr<Box> create() const;

    // 모양만 뽑는다 (타이틀 장식 박스 등)
    ShapeType pickShape() const;

    // 종류에 맞는 박스 객체를 만든다. 부모 포인터(Box)로 돌려주므로 받는 쪽은 종류를 몰라도 된다.
    static std::unique_ptr<Box> makeBox(BoxKind kind, ShapeType shape);

private:
    BoxKind pickKind() const;

    int m_stickRate;
    BoxMix m_mix;
};
