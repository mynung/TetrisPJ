#pragma once
#include <memory>
#include <vector>

#include "Box.h"

// 박스 견본 하나와 나올 비율(%). 예) {냉동 박스 견본, 15} → 15% 확률로 냉동 박스
struct BoxChance
{
    std::unique_ptr<Box> prototype;   // 견본. 견본의 모양은 쓰지 않는다 (만들 때마다 모양을 새로 뽑는다)
    int percent = 0;
};

// 컨베이어에서 다음 박스를 만들어 내는 곳 (원본 make_new_block).
// 모양은 막대 확률로, 종류는 견본 목록의 비율로 따로 뽑는다. 난수는 원본과 같은 rand() (srand는 게임 시작 때 한 번).
// 종류를 고른 뒤에는 그 견본에게 clone(모양)을 시킨다 → 이 클래스는 어떤 박스 클래스가 있는지 모른다.
// 새 박스 종류를 넣을 때 이 파일은 고치지 않는다 (스테이지 데이터에 견본 한 줄만 더한다).
class BoxFactory
{
public:
    // stickRate: 막대(I)가 나올 확률(%, 0~100). 막대가 아니면 나머지 6종 중 하나가 균등하게 나온다.
    // chances: 견본과 비율. unique_ptr는 복사가 안 되므로 목록째 넘겨받는다(std::move).
    // 막대 확률이 범위 밖이거나, 견본이 비었거나, 비율이 음수거나, 비율 합이 0이면 std::invalid_argument.
    // 비율이 0인 견본은 버린다 (나오지 않는 박스)
    BoxFactory(int stickRate, std::vector<BoxChance> chances);

    // 새 박스 하나 (모양·종류 모두 무작위)
    std::unique_ptr<Box> create() const;

    // 종류를 정해서 하나 (시연 모드의 숫자 키). 모양은 무작위. 없는 번호면 std::out_of_range
    std::unique_ptr<Box> create(int kindIndex) const;

    // 나올 수 있는 박스 종류 수와 그 견본. 근무 안내·게임 설명이 견본의 이름·설명·글자를 읽는다
    int kindCount() const { return static_cast<int>(m_chances.size()); }
    const Box& kind(int index) const;   // 없는 번호면 std::out_of_range

private:
    ShapeType pickShape() const;

    int m_stickRate;
    std::vector<BoxChance> m_chances;   // 비율이 0보다 큰 견본만
    int m_totalPercent = 0;
};
