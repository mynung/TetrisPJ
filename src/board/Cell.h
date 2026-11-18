#pragma once
#include <string_view>

#include "../common/GameTypes.h"

// 게임판 한 칸에 무엇이 쌓여 있는지.
// 박스가 고정되면 박스 객체는 사라지고, 게임판에는 이 칸 정보(종류 + 색)만 남는다.
// → 게임판은 박스 클래스를 몰라도 되고, 줄을 지울 때 보너스 판정은 칸 종류만 보고 한다.
enum class CellKind
{
    Empty,     // 빈칸
    Normal,    // 일반 박스 ■
    Fragile,   // 파손주의 박스 ▣ (아직 안 깨짐)
    Frozen,    // 냉동 박스 ▤
    Broken     // 파손된 박스 ▒
};

struct Cell
{
    CellKind kind = CellKind::Empty;
    Color color = Color::Black;

    bool isEmpty() const { return kind == CellKind::Empty; }
};

// 칸 종류 → 화면에 찍을 글자 (모두 화면 2열).
// 색만으로 구분하지 않도록 종류마다 글자도 다르게 한다 (기획안: 박스는 글자와 색을 둘 다 다르게).
constexpr std::string_view glyphOf(CellKind kind)
{
    switch (kind)
    {
    case CellKind::Normal:
        return "■";
    case CellKind::Fragile:
        return "▣";
    case CellKind::Frozen:
        return "▤";
    case CellKind::Broken:
        return "▒";
    case CellKind::Empty:
        break;
    }
    return "  ";
}
