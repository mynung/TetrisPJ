#pragma once
#include <array>

#include "../common/GameTypes.h"

// 박스 모양 7종. 순서와 회전 데이터는 원본 tetris.cpp의 block[7][4][4][4]와 같다.
enum class ShapeType
{
    I,   // 막대
    O,   // 네모
    T,   // 'ㅓ'
    J,   // 'ㄱ'
    L,   // 'ㄴ'
    Z,
    S
};

constexpr int kShapeCount = 7;
constexpr int kRotationCount = 4;

// 모양 데이터(어느 칸을 차지하는지, 원래 색)를 한곳에 모은 조회 함수들.
// 박스 "종류"(일반·파손주의·냉동)와 "모양"을 따로 둔 이유: 파손주의인 막대, 냉동인 T자처럼
// 모양과 종류를 자유롭게 조합하기 위해서다. 모양마다 클래스를 만들면 7 × 3 = 21개가 필요해진다.
namespace shape
{
    // rotation 상태(0~3)에서 모양이 차지하는 칸 4개. 4×4 틀의 왼쪽 위가 (0, 0)
    const std::array<Point, 4>& cells(ShapeType type, int rotation);

    // 일반 박스일 때의 색 (원본 show_cur_block의 색)
    Color color(ShapeType type);

    // ↑ 키 한 번 = 시계 방향 90도 회전 후의 회전 상태
    int nextRotation(int rotation);

    // 0~6 → ShapeType (범위 밖이면 std::out_of_range)
    ShapeType fromIndex(int index);
}
