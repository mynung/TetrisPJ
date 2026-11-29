#pragma once
#include "../common/GameTypes.h"

// 칸 종류: 게임판·수당 규칙이 칸을 구분할 때 쓴다 (화면에 쓰는 글자와 색은 Cell에 따로 들어 있다)
enum class CellKind
{
    Empty,     // 빈칸
    Normal,    // 일반 박스
    Fragile,   // 파손주의 박스 (안 깨진 채 출고하면 안전 적재 보너스)
    Frozen,    // 냉동 박스 (시간이 지나면 녹고, 한 줄에 모아 출고하면 보너스)
    Heavy,     // 중량 박스
    Broken     // 파손된 박스 (깨짐·녹음·눌림)
};

// 게임판 한 칸에 무엇이 쌓여 있는지 (종류 + 색 + 글자).
// 박스가 고정되면 박스 객체는 사라지고 게임판에는 이 칸 정보만 남는다.
// → 게임판은 박스 클래스를 몰라도 되고, 화면은 박스 종류를 몰라도 글자와 색만으로 그린다.
struct Cell
{
    CellKind kind = CellKind::Empty;
    Color color = Color::Black;
    // 화면에 찍을 글자. 박스 클래스가 문자열 리터럴("■")로 정한다.
    // 리터럴은 프로그램이 끝날 때까지 메모리에 남아 있으므로 이 포인터를 칸에 오래 들고 있어도 된다.
    // 글자를 정하지 않은 칸은 "??"로 그려져 바로 눈에 띈다
    const char* glyph = "??";
    int thawLeftMs = 0;   // 냉동 칸이 녹을 때까지 남은 시간. 0이면 녹지 않는다

    bool isEmpty() const { return kind == CellKind::Empty; }
};

// 파손된 칸 ▒ (파손주의가 깨짐, 냉동이 녹음, 중량 박스에 눌림)
inline Cell brokenCell()
{
    return Cell{CellKind::Broken, Color::DarkGray, "▒", 0};
}
