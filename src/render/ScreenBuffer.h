#pragma once
#include <cstddef>
#include <string>
#include <vector>        // [12주] std::vector

#include "../common/GameTypes.h"   // Color, Point

// 화면 칸 하나: 찍을 글자 하나와 그 색.
// 2열 글자(한글·■ 등)는 왼쪽 칸에 글자를 두고, 오른쪽 칸은 '꼬리(tail)'로 표시한다.
class ScreenCell
{
public:
    ScreenCell();                                                  // 빈칸 (공백, 회색)
    ScreenCell(const std::string& glyph, Color color, bool tail);

    const std::string& getGlyph() const;
    Color getColor() const;
    bool isTail() const;

    // 두 칸이 같은가 (글자·색·꼬리 여부가 모두 같을 때). 바뀐 칸을 찾을 때 쓴다
    bool operator==(const ScreenCell& other) const;

private:
    std::string m_glyph;   // 이 칸에 찍을 글자 하나 (꼬리 칸은 빈 문자열)
    Color m_color;
    bool m_isTail;         // 2열 글자의 오른쪽 절반이면 true
};

// 화면 한 장을 메모리에 담아 두는 칸 배열. 콘솔에는 아무것도 출력하지 않는다.
// ConsoleRenderer가 '이번에 그리는 화면'과 '지금 보이는 화면' 두 장을 들고 비교하는 데 쓴다.
// 콘솔 API를 쓰지 않으므로 콘솔 창 없이도 테스트할 수 있다.
//
// 글자 폭 규칙: ASCII 글자(첫 바이트 0x00~0x7F)는 1열, 그 밖의 글자(한글·■·┏ 등)는 2열.
// 단, setNarrowGlyphs로 알려 준 기호(콘솔이 1열로 그린다고 잰 것)는 1열로 놓는다.
class ScreenBuffer
{
public:
    // columns열 × rows행, 모든 칸이 빈칸인 화면. 크기가 1보다 작으면 std::invalid_argument
    ScreenBuffer(int columns, int rows);

    int getWidth() const;
    int getHeight() const;

    void clear();                                                     // 모든 칸을 빈칸으로
    void putText(Point pos, const std::string& text, Color color);      // pos부터 한 줄 쓰기 (규칙은 .cpp 참고)
    const ScreenCell& at(Point pos) const;                            // 화면 밖 좌표면 std::out_of_range
    bool isWideAt(Point pos) const;                                   // pos가 2열 글자의 왼쪽 칸인가

    // 콘솔이 1열로 그린다고 잰 기호들 (ConsoleRenderer가 시작할 때 잰다). 비어 있으면 기본 규칙 그대로
    void setNarrowGlyphs(const std::vector<std::string>& glyphs);

    // 이 화면에서 text[index] 글자가 차지하는 열 수 (기본 규칙 + setNarrowGlyphs). index가 끝이면 0
    int columnsAt(const std::string& text, std::size_t index) const;

    // 이 프로그램의 문자열이 UTF-8로 컴파일됐는가 ("가"가 3바이트면 UTF-8, 2바이트면 CP949).
    // 프로젝트 설정(/utf-8 옵션)에 따라 정해지므로, 인코딩 설정이 바뀌어도 코드를 고칠 필요가 없다.
    static bool isUtf8Build();

    // text[index]에서 시작하는 글자 하나가 몇 바이트인가 (UTF-8: 1~4, CP949: 1~2). index가 끝이면 0
    static std::size_t glyphBytes(const std::string& text, std::size_t index);

    // 그 글자가 화면에서 몇 열을 차지하는가 (1 또는 2). index가 끝이면 0
    static int glyphWidth(const std::string& text, std::size_t index);

private:
    std::size_t indexOf(Point pos) const;   // (x, y) → m_cells 번호. 범위 검사는 부르는 쪽이 한다
    void putGlyph(Point pos, const std::string& glyph, int glyphColumns, Color color);

    int m_width;
    int m_height;
    std::vector<ScreenCell> m_cells;        // [12주] (x, y) 칸 = m_cells[y * m_width + x]
    std::vector<std::string> m_narrowGlyphs;   // 1열로 그려지는 기호들 (한글은 들어가지 않는다)
};
