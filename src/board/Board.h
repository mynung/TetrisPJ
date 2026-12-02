#pragma once
#include <array>
#include <vector>

#include "Cell.h"

// 트럭 짐칸(게임판). 쌓인 칸, 충돌 검사, 줄 삭제를 맡는다
// x는 0(왼쪽)~kWidth-1, y는 0(맨 위)~kHeight-1. 벽과 바닥은 범위 검사로 처리한다
class Board
{
public:
    static constexpr int kWidth = kBoardWidth;
    static constexpr int kHeight = kBoardHeight;

    using Row = std::array<Cell, kWidth>;

    const Cell& at(Point pos) const;

    // 이 위치가 비어 있나. 위쪽 밖(y < 0)은 비어 있는 것으로 본다
    bool isFree(Point pos) const;

    // 칸들이 모두 isFree인가
    bool canPlace(const std::vector<Point>& cells) const;

    // 칸들을 고정한다. 위쪽 밖에 걸리면 고정하지 않고 false (적재 실패)
    bool lock(const std::vector<Point>& cells, Cell cell);

    // 꽉 찬 줄 번호 (위에서부터)
    std::vector<int> findFullRows() const;

    // rows 줄들을 지우고 위 줄을 내린다. 지운 줄 내용을 돌려준다 (보너스 판정용)
    std::vector<Row> clearRows(const std::vector<int>& rows);

    // 가장 높이 쌓인 줄 번호 (비었으면 kHeight)
    int topFilledRow() const;

    // 냉동 칸 해동. 녹은 칸 수를 돌려준다
    int updateThaw(int dtMs);

    // 중량 박스 주변의 박스를 ▒로 바꾼다. 바뀐 칸 수를 돌려준다
    int crushAround(const std::vector<Point>& cells);

private:
    bool isRowFull(int y) const;
    static bool isInside(Point pos);

    std::array<Row, kHeight> m_rows{};
};
