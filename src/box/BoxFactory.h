#pragma once
#include <memory>
#include <vector>

#include "Box.h"

// 박스 종류 비율. 예) {60, 15, 15, 10} → 일반 60%, 파손주의 15%, 냉동 15%, 중량 10%
struct BoxMix
{
    int normal = 100;
    int fragile = 0;
    int frozen = 0;
    int heavy = 0;
};

// 박스 종류 (BoxFactory가 어떤 클래스로 만들지 고를 때 쓴다)
enum class BoxKind
{
    Normal,
    Fragile,
    Frozen,
    Heavy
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
    // thawMs: 냉동 박스가 녹기까지 걸리는 시간 (0이면 녹지 않음)
    // 값이 범위 밖이거나 비율·시간이 음수, 비율 합이 0이면 std::invalid_argument
    BoxFactory(int stickRate, BoxMix mix, int thawMs);

    // 새 박스 하나
    std::unique_ptr<Box> create() const;

    // 이 공장에서 나올 수 있는 종류들 (비율이 0보다 큰 것, BoxKind 순서). 근무 설명 화면에 쓴다
    std::vector<BoxKind> kinds() const;

    // 종류에 맞는 박스 객체를 만든다. 부모 포인터(Box)로 돌려주므로 받는 쪽은 종류를 몰라도 된다.
    std::unique_ptr<Box> makeBox(BoxKind kind, ShapeType shape) const;

private:
    ShapeType pickShape() const;
    BoxKind pickKind() const;

    int m_stickRate;
    BoxMix m_mix;
    int m_thawMs;
};
