#pragma once
#include <array>
#include <vector>

#include "Cell.h"

// 트럭 짐칸(게임판). 쌓인 칸을 기억하고 충돌 검사·고정·줄 삭제만 한다.
// 화면 출력, 점수, 연출은 모른다.
// (원본 check_full_line()은 줄 삭제 + 애니메이션 + 점수 + 출력을 한 함수에서 했다 → 책임을 나눔)
//
// 좌표: x = 0(왼쪽) ~ kWidth-1, y = 0(맨 위) ~ kHeight-1(맨 아래).
// 벽과 바닥은 배열에 넣지 않고 범위 검사로 처리한다. (원본은 total_block[21][14]에 벽을 1로 넣어 두었다)
class Board
{
public:
    static constexpr int kWidth = kBoardWidth;
    static constexpr int kHeight = kBoardHeight;

    using Row = std::array<Cell, kWidth>;

    // 모든 칸을 비운다
    void reset();

    // (x, y) 칸. 게임판 밖이면 std::out_of_range
    const Cell& at(Point pos) const;

    // 이 위치에 박스 칸이 들어갈 수 있나.
    // 좌우 벽·바닥 밖이면 false. 위쪽 밖(y < 0)은 막 나온 박스가 지나가는 공간이라 비어 있는 것으로 본다.
    // (원본 strike_check는 y가 음수일 때도 total_block[y+i]를 읽어 배열 밖을 읽었다)
    bool isFree(Point pos) const;

    // 칸들이 모두 isFree인가
    bool canPlace(const std::vector<Point>& cells) const;

    // 칸들을 cell로 고정한다.
    // 한 칸이라도 위쪽 밖(y < 0)에 걸려 있으면 아무것도 고정하지 않고 false → 적재 실패.
    // 다른 칸과 겹치거나 좌우·아래 밖이면 std::invalid_argument (부르는 쪽이 canPlace로 확인했어야 함)
    bool lock(const std::vector<Point>& cells, Cell cell);

    // 꽉 찬 줄 번호 (위에서부터 오름차순). 줄을 지우기 전에 연출하려고 찾기와 지우기를 나눴다.
    std::vector<int> findFullRows() const;

    // rows에 적힌 줄들을 지우고, 그 위의 줄들을 아래로 내린다.
    // 지운 줄의 내용을 돌려준다 (냉동 묶음·안전 적재 같은 보너스 판정용).
    // 떨어져 있는 줄(예: 맨 아래와 아래에서 세 번째)도 한 번에 정확히 지운다.
    std::vector<Row> clearRows(const std::vector<int>& rows);

    // 맨 위 줄 위쪽까지 얼마나 쌓였는지 (가장 높은 칸이 있는 줄 번호, 비었으면 kHeight)
    int topFilledRow() const;

    // 냉동 칸의 남은 시간을 dtMs만큼 줄이고, 다 된 칸은 파손된 칸 ▒로 바꾼다. 녹은 칸 수를 돌려준다
    int updateThaw(int dtMs);

    // cells(방금 고정한 중량 박스)의 상하좌우에 붙은 칸 중 아직 안 깨진 박스를 ▒로 바꾼다.
    // cells 자신과 빈칸은 건드리지 않는다. 바뀐 칸 수를 돌려준다
    int crushAround(const std::vector<Point>& cells);

private:
    bool isRowFull(int y) const;      // y번 줄이 꽉 찼나
    static bool isInside(Point pos);

    std::array<Row, kHeight> m_rows{};
};
