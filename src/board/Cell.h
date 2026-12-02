#pragma once
#include "../common/GameTypes.h"

// 칸 종류
enum class CellKind
{
    Empty,
    Normal,    // 일반 박스
    Fragile,   // 파손주의 박스
    Frozen,    // 냉동 박스
    Heavy,     // 중량 박스
    Broken     // 파손된 박스
};

// 게임판 한 칸 (종류 + 색 + 글자)
struct Cell
{
    CellKind kind = CellKind::Empty;
    Color color = Color::Black;
    // 화면에 찍을 글자. 포인터로 들고 있으므로 문자열 리터럴만 넣는다
    const char* glyph = "??";
    int thawLeftMs = 0;   // 녹을 때까지 남은 시간 (0이면 안 녹는다)

    bool isEmpty() const { return kind == CellKind::Empty; }
};

// 파손된 칸 ▒
inline Cell brokenCell()
{
    return Cell{CellKind::Broken, Color::DarkGray, "▒", 0};
}
