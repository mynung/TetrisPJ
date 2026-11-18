#include "Shape.h"

#include <stdexcept>
#include <string_view>

namespace
{
    using Pattern = std::array<std::string_view, 4>;   // 4×4 틀 한 장. '#' = 박스가 있는 칸

    // 원본 block[7][4][4][4]를 그림처럼 옮겨 적었다. [모양][회전]
    // 숫자 배열 대신 그림으로 두면 모양이 맞는지 눈으로 바로 확인할 수 있다.
    constexpr std::array<std::array<Pattern, kRotationCount>, kShapeCount> kPatterns{{
        // I 막대
        {{ {"#...", "#...", "#...", "#..."}, {"####", "....", "....", "...."},
           {"#...", "#...", "#...", "#..."}, {"####", "....", "....", "...."} }},
        // O 네모
        {{ {"##..", "##..", "....", "...."}, {"##..", "##..", "....", "...."},
           {"##..", "##..", "....", "...."}, {"##..", "##..", "....", "...."} }},
        // T 'ㅓ'
        {{ {".#..", "##..", ".#..", "...."}, {"###.", ".#..", "....", "...."},
           {"#...", "##..", "#...", "...."}, {".#..", "###.", "....", "...."} }},
        // J 'ㄱ'
        {{ {"##..", ".#..", ".#..", "...."}, {"###.", "#...", "....", "...."},
           {"#...", "#...", "##..", "...."}, {"..#.", "###.", "....", "...."} }},
        // L 'ㄴ'
        {{ {"##..", "#...", "#...", "...."}, {"#...", "###.", "....", "...."},
           {".#..", ".#..", "##..", "...."}, {"###.", "..#.", "....", "...."} }},
        // Z
        {{ {"##..", ".##.", "....", "...."}, {".#..", "##..", "#...", "...."},
           {"##..", ".##.", "....", "...."}, {".#..", "##..", "#...", "...."} }},
        // S
        {{ {".##.", "##..", "....", "...."}, {"#...", "##..", ".#..", "...."},
           {".##.", "##..", "....", "...."}, {"#...", "##..", ".#..", "...."} }},
    }};

    using CellTable = std::array<std::array<std::array<Point, 4>, kRotationCount>, kShapeCount>;

    // 그림 → 좌표 표. 프로그램에서 처음 쓸 때 한 번만 만든다.
    // 한 장에 '#'가 정확히 4개가 아니면 데이터를 잘못 옮긴 것이므로 바로 알린다.
    CellTable buildTable()
    {
        CellTable table{};
        for (int s = 0; s < kShapeCount; ++s)
        {
            for (int r = 0; r < kRotationCount; ++r)
            {
                const Pattern& pattern = kPatterns.at(static_cast<std::size_t>(s)).at(static_cast<std::size_t>(r));
                std::size_t count = 0;
                for (int y = 0; y < 4; ++y)
                {
                    for (int x = 0; x < 4; ++x)
                    {
                        if (pattern.at(static_cast<std::size_t>(y)).at(static_cast<std::size_t>(x)) != '#')
                        {
                            continue;
                        }
                        if (count >= 4)
                        {
                            throw std::logic_error("Shape: 모양 데이터의 칸 수가 4개가 아님");
                        }
                        table[static_cast<std::size_t>(s)][static_cast<std::size_t>(r)][count] = Point{x, y};
                        ++count;
                    }
                }
                if (count != 4)
                {
                    throw std::logic_error("Shape: 모양 데이터의 칸 수가 4개가 아님");
                }
            }
        }
        return table;
    }

    const CellTable& table()
    {
        static const CellTable kTable = buildTable();
        return kTable;
    }
}

namespace shape
{
    const std::array<Point, 4>& cells(ShapeType type, int rotation)
    {
        if (rotation < 0 || rotation >= kRotationCount)
        {
            throw std::out_of_range("shape::cells: 회전 상태는 0~3");
        }
        return table()[static_cast<std::size_t>(type)][static_cast<std::size_t>(rotation)];
    }

    Color color(ShapeType type)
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

    int nextRotation(int rotation)
    {
        // 원본 데이터는 회전 번호가 1 늘 때 반시계 방향으로 돈다. 기획안은 ↑ = 시계 방향이므로 1 줄인다.
        return (rotation + kRotationCount - 1) % kRotationCount;
    }

    ShapeType fromIndex(int index)
    {
        if (index < 0 || index >= kShapeCount)
        {
            throw std::out_of_range("shape::fromIndex: 모양 번호는 0~6");
        }
        return static_cast<ShapeType>(index);
    }
}
