#pragma once
#include "Box.h"

// 냉동 박스 ▤ (2일차부터).
// 1. 한 줄에 ▤ 칸이 여러 개(PayKeeper::kFrozenBundleMinCells) 이상인 채로 지워지면 "냉동 묶음" 보너스.
//    판정은 PayKeeper가 지운 줄의 칸 종류를 보고 한다.
// 2. 고정된 뒤 thawMs 안에 출고하지 못하면 녹아서 ▒(파손된 박스)가 된다 (해동).
//    녹는 시간은 칸(Cell)에 같이 적혀 게임판에 남고, Board::updateThaw가 줄인다.
class FrozenBox : public Box
{
public:
    // thawMs: 고정된 뒤 녹을 때까지 걸리는 시간. 0이면 녹지 않는다. 음수면 std::invalid_argument
    FrozenBox(ShapeType shape, int thawMs);

    std::unique_ptr<Box> clone(ShapeType shape) const override;   // 같은 녹는 시간으로
    std::string kindName() const override;
    std::string description() const override;   // "45초 안에 출고 못 하면 녹아서 파손 ..."
    Cell cell() const override;                 // ▤ 어두운 하늘색 + 녹을 때까지 남은 시간

private:
    int m_thawMs;
};
