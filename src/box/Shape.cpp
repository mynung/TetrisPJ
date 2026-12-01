#include "Shape.h"

#include <stdexcept>

// 원본 block[7][4][4][4]를 그림처럼 옮겨 적었다. [모양][회전][줄]. '#' = 박스가 있는 칸
// 숫자 배열 대신 그림으로 두면 모양이 맞는지 눈으로 바로 확인할 수 있다.
static const char* const kPatterns[kShapeCount][kRotationCount][4] = {
    // I 막대
    { {"#...", "#...", "#...", "#..."}, {"####", "....", "....", "...."},
      {"#...", "#...", "#...", "#..."}, {"####", "....", "....", "...."} },
    // O 네모
    { {"##..", "##..", "....", "...."}, {"##..", "##..", "....", "...."},
      {"##..", "##..", "....", "...."}, {"##..", "##..", "....", "...."} },
    // T 'ㅓ'
    { {".#..", "##..", ".#..", "...."}, {"###.", ".#..", "....", "...."},
      {"#...", "##..", "#...", "...."}, {".#..", "###.", "....", "...."} },
    // J 'ㄱ'
    { {"##..", ".#..", ".#..", "...."}, {"###.", "#...", "....", "...."},
      {"#...", "#...", "##..", "...."}, {"..#.", "###.", "....", "...."} },
    // L 'ㄴ'
    { {"##..", "#...", "#...", "...."}, {"#...", "###.", "....", "...."},
      {".#..", ".#..", "##..", "...."}, {"###.", "..#.", "....", "...."} },
    // Z
    { {"##..", ".##.", "....", "...."}, {".#..", "##..", "#...", "...."},
      {"##..", ".##.", "....", "...."}, {".#..", "##..", "#...", "...."} },
    // S
    { {".##.", "##..", "....", "...."}, {"#...", "##..", ".#..", "...."},
      {".##.", "##..", "....", "...."}, {"#...", "##..", ".#..", "...."} },
};

std::vector<Point> ShapeTable::cells(ShapeType type, int rotation)
{
    if (rotation < 0 || rotation >= kRotationCount)
    {
        throw std::out_of_range("ShapeTable::cells: 회전 상태는 0~3");
    }
    const int shape = static_cast<int>(type);

    // 4×4 그림을 훑으면서 '#'인 칸의 좌표를 모은다
    std::vector<Point> result;
    for (int y = 0; y < 4; ++y)
    {
        for (int x = 0; x < 4; ++x)
        {
            if (kPatterns[shape][rotation][y][x] == '#')
            {
                result.push_back(Point{x, y});
            }
        }
    }
    return result;
}

Color ShapeTable::color(ShapeType type)
{
    switch (type)
    {
    case ShapeType::I:
        return Color::Red;
    case ShapeType::O:
        return Color::Blue;
    case ShapeType::T:
        return Color::SkyBlue;
    case ShapeType::J:
        return Color::White;
    case ShapeType::L:
        return Color::Yellow;
    case ShapeType::Z:
        return Color::Violet;
    case ShapeType::S:
        return Color::Green;
    }
    return Color::Gray;
}

int ShapeTable::nextRotation(int rotation)
{
    // 원본 데이터는 회전 번호가 1 늘 때 반시계 방향으로 돈다. 기획안은 ↑ = 시계 방향이므로 1 줄인다.
    return (rotation + kRotationCount - 1) % kRotationCount;
}
