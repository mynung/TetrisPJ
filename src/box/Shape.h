#pragma once
#include <vector>

#include "../common/GameTypes.h"

// 박스 모양 7종 (원본 block 순서)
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

// 모양 데이터(차지하는 칸, 기본 색). static 함수만 있다
class ShapeTable
{
public:
    // rotation(0~3)에서 차지하는 칸 4개
    static std::vector<Point> cells(ShapeType type, int rotation);

    // 일반 박스일 때의 색
    static Color color(ShapeType type);

    // 시계 방향으로 돌린 뒤의 회전 상태
    static int nextRotation(int rotation);
};
