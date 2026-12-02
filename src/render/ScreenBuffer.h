#pragma once
#include <cstddef>
#include <string>
#include <vector>        // [12주] std::vector

#include "../common/GameTypes.h"

// 화면 칸 하나 (글자 + 색). 2열 글자의 오른쪽 칸은 꼬리(tail)
class ScreenCell
{
public:
    ScreenCell();                                                  // 빈칸
    ScreenCell(const std::string& glyph, Color color, bool tail);

    const std::string& getGlyph() const;
    Color getColor() const;
    bool isTail() const;

    // 두 칸이 같은가 (바뀐 칸 찾기용)
    bool operator==(const ScreenCell& other) const;

private:
    std::string m_glyph;   // 꼬리 칸은 빈 문자열
    Color m_color;
    bool m_isTail;
};

// 화면 한 장을 담아 두는 칸 배열 (콘솔에는 출력하지 않는다). 글자 폭은 ASCII 1열, 그 밖 2열
class ScreenBuffer
{
public:
    // columns열 × rows행 빈 화면
    ScreenBuffer(int columns, int rows);

    int getWidth() const;
    int getHeight() const;

    void clear();
    void putText(Point pos, const std::string& text, Color color);      // pos부터 한 줄 쓰기
    const ScreenCell& at(Point pos) const;
    bool isWideAt(Point pos) const;                                   // pos가 2열 글자의 왼쪽 칸인가

    // 콘솔이 1열로 그린다고 잰 기호들
    void setNarrowGlyphs(const std::vector<std::string>& glyphs);

    // text[index] 글자가 차지하는 열 수
    int columnsAt(const std::string& text, std::size_t index) const;

    // 문자열이 UTF-8로 컴파일됐는가
    static bool isUtf8Build();

    // text[index] 글자의 바이트 수
    static std::size_t glyphBytes(const std::string& text, std::size_t index);

    // 그 글자의 열 수 (1 또는 2)
    static int glyphWidth(const std::string& text, std::size_t index);

private:
    std::size_t indexOf(Point pos) const;   // (x, y) → m_cells 번호
    void putGlyph(Point pos, const std::string& glyph, int glyphColumns, Color color);

    int m_width;
    int m_height;
    std::vector<ScreenCell> m_cells;        // [12주] (x, y) 칸 = m_cells[y * m_width + x]
    std::vector<std::string> m_narrowGlyphs;
};
