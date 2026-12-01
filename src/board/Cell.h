#pragma once
#include "../common/GameTypes.h"

// 게임판 한 칸에 무엇이 쌓여 있는지.
// 박스가 고정되면 박스 객체는 사라지고, 게임판에는 이 칸 정보(종류 + 색)만 남는다.
// → 게임판은 박스 클래스를 몰라도 되고, 줄을 지울 때 보너스 판정은 칸 종류만 보고 한다.
enum class CellKind
{
    Empty,     // 빈칸
    Normal,    // 일반 박스 ■
    Fragile,   // 파손주의 박스 ▣ (아직 안 깨짐)
    Frozen,    // 냉동 박스 ▤ (시간이 지나면 녹아서 ▒)
    Heavy,     // 중량 박스 ▩
    Broken     // 파손된 박스 ▒
};

struct Cell
{
    CellKind kind = CellKind::Empty;
    Color color = Color::Black;
    int thawLeftMs = 0;   // 냉동 칸이 녹을 때까지 남은 시간. 0이면 녹지 않는다

    bool isEmpty() const { return kind == CellKind::Empty; }
};

// 파손된 칸 ▒ (파손주의가 깨짐, 냉동이 녹음, 중량 박스에 눌림)
inline Cell brokenCell()
{
    return Cell{CellKind::Broken, Color::DarkGray, 0};
}

// 칸 종류 → 화면에 찍을 글자 (모두 화면 2열).
// 색만으로 구분하지 않도록 종류마다 글자도 다르게 한다 (기획안: 박스는 글자와 색을 둘 다 다르게).
// 짧은 함수라 헤더에 inline으로 둔다.
inline const char* glyphOf(CellKind kind)
{
    switch (kind)
    {
    case CellKind::Normal:
        return "■";
    case CellKind::Fragile:
        return "▣";
    case CellKind::Frozen:
        return "▤";
    case CellKind::Heavy:
        return "▩";
    case CellKind::Broken:
        return "▒";
    default:
        return "  ";
    }
}
