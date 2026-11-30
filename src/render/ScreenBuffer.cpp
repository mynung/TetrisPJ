#include "ScreenBuffer.h"

#include <algorithm>   // [14주] std::find

#include <stdexcept>   // std::invalid_argument, std::out_of_range

// ---------------- ScreenCell ----------------

ScreenCell::ScreenCell()
    : m_glyph(" "), m_color(Color::Gray), m_isTail(false)
{
}

ScreenCell::ScreenCell(const std::string& glyph, Color color, bool tail)
    : m_glyph(glyph), m_color(color), m_isTail(tail)
{
}

const std::string& ScreenCell::getGlyph() const
{
    return m_glyph;
}

Color ScreenCell::getColor() const
{
    return m_color;
}

bool ScreenCell::isTail() const
{
    return m_isTail;
}

bool ScreenCell::operator==(const ScreenCell& other) const
{
    return m_glyph == other.m_glyph && m_color == other.m_color && m_isTail == other.m_isTail;
}

// ---------------- ScreenBuffer ----------------

ScreenBuffer::ScreenBuffer(int columns, int rows)
    : m_width(columns), m_height(rows), m_cells()
{
    if (columns < 1 || rows < 1)
    {
        throw std::invalid_argument("ScreenBuffer: 화면 크기는 1x1 이상이어야 합니다");
    }
    const int count = columns * rows;
    for (int i = 0; i < count; ++i)
    {
        m_cells.push_back(ScreenCell());   // 빈칸으로 채운다
    }
}

int ScreenBuffer::getWidth() const
{
    return m_width;
}

int ScreenBuffer::getHeight() const
{
    return m_height;
}

void ScreenBuffer::clear()
{
    for (ScreenCell& cell : m_cells)   // 범위 기반 for: &로 받아야 복사본이 아니라 원소 자체가 바뀐다
    {
        cell = ScreenCell();
    }
}

const ScreenCell& ScreenBuffer::at(Point pos) const
{
    if (pos.x < 0 || pos.x >= m_width || pos.y < 0 || pos.y >= m_height)
    {
        throw std::out_of_range("ScreenBuffer::at: 화면 밖 좌표입니다");
    }
    return m_cells[indexOf(pos)];
}

bool ScreenBuffer::isWideAt(Point pos) const
{
    if (at(pos).isTail() || pos.x + 1 >= m_width)   // at이 범위 검사를 겸한다
    {
        return false;
    }
    return at(Point{pos.x + 1, pos.y}).isTail();
}

bool ScreenBuffer::isUtf8Build()
{
    // sizeof는 문자열이 차지하는 바이트 수(끝의 0 포함): UTF-8이면 3 + 1 = 4, CP949면 2 + 1 = 3
    return sizeof("가") == 4;
}

std::size_t ScreenBuffer::glyphBytes(const std::string& text, std::size_t index)
{
    if (index >= text.length())
    {
        return 0;
    }

    const unsigned char first = static_cast<unsigned char>(text[index]);
    std::size_t bytes = 1;                  // 0x00~0x7F: ASCII 1바이트
    if (first >= 0x80)
    {
        if (isUtf8Build())
        {
            // UTF-8은 첫 바이트가 어느 범위에 있는지로 글자 길이를 안다
            if (first >= 0xF0)
            {
                bytes = 4;
            }
            else if (first >= 0xE0)
            {
                bytes = 3;                  // 한글, ■, ┏ 등
            }
            else if (first >= 0xC0)
            {
                bytes = 2;
            }
            // 0x80~0xBF는 글자 중간의 바이트(깨진 문자열) → 1바이트로 보고 넘어간다
        }
        else
        {
            bytes = 2;                      // CP949: 0x80 이상이면 2바이트 글자의 첫 바이트
        }
    }

    const std::size_t remaining = text.length() - index;
    if (bytes > remaining)
    {
        bytes = remaining;                  // 문자열 끝에서 잘린 글자는 남은 바이트만큼만
    }
    return bytes;
}

void ScreenBuffer::setNarrowGlyphs(const std::vector<std::string>& glyphs)
{
    m_narrowGlyphs = glyphs;
}

int ScreenBuffer::columnsAt(const std::string& text, std::size_t index) const
{
    const int columns = glyphWidth(text, index);   // 기본 규칙: ASCII 1열, 그 밖 2열
    if (columns != 2 || m_narrowGlyphs.empty())
    {
        return columns;
    }
    const std::string glyph = text.substr(index, glyphBytes(text, index));
    // [14주] find: 처음으로 같은 값이 나오는 자리를 돌려준다. 없으면 end()
    const bool isNarrow = std::find(m_narrowGlyphs.begin(), m_narrowGlyphs.end(), glyph) != m_narrowGlyphs.end();
    return isNarrow ? 1 : 2;
}

int ScreenBuffer::glyphWidth(const std::string& text, std::size_t index)
{
    if (index >= text.length())
    {
        return 0;
    }
    const unsigned char first = static_cast<unsigned char>(text[index]);
    if (first < 0x80)
    {
        return 1;
    }
    return 2;
}

void ScreenBuffer::putText(Point pos, const std::string& text, Color color)
{
    if (pos.y < 0 || pos.y >= m_height)
    {
        return;                             // 화면 위·아래 밖 줄은 통째로 버린다
    }

    int x = pos.x;
    std::size_t index = 0;
    while (index < text.length())
    {
        const std::size_t bytes = glyphBytes(text, index);
        const unsigned char first = static_cast<unsigned char>(text[index]);
        if (first < 0x20 || first == 0x7F)  // 줄바꿈·탭 같은 제어 문자는 화면에 찍지 않는다
        {
            index += bytes;
            continue;
        }

        const int glyphColumns = columnsAt(text, index);
        if (x >= m_width)
        {
            break;                          // 오른쪽 밖: 뒤 글자도 모두 밖이다
        }

        const bool insideLeft = x >= 0;
        const bool insideRight = x + glyphColumns <= m_width;
        // 콘솔은 오른쪽 아래 끝 칸에 글자를 쓰면 화면 전체가 한 줄 위로 밀린다 → 그 칸에 닿는 글자는 버린다
        const bool touchesCorner = (pos.y == m_height - 1) && (x + glyphColumns == m_width);
        if (insideLeft && insideRight && !touchesCorner)
        {
            // 글자 하나를 잘라 칸에 저장한다
            putGlyph(Point{x, pos.y}, text.substr(index, bytes), glyphColumns, color);
        }

        x += glyphColumns;
        index += bytes;
    }
}

std::size_t ScreenBuffer::indexOf(Point pos) const
{
    return static_cast<std::size_t>(pos.y) * static_cast<std::size_t>(m_width)
        + static_cast<std::size_t>(pos.x);
}

void ScreenBuffer::putGlyph(Point pos, const std::string& glyph, int glyphColumns, Color color)
{
    // ① pos가 2열 글자의 오른쪽 절반(꼬리)이면, 그 글자의 왼쪽 절반만 남게 되므로 빈칸으로 바꾼다
    if (m_cells[indexOf(pos)].isTail() && pos.x > 0)
    {
        m_cells[indexOf(Point{pos.x - 1, pos.y})] = ScreenCell();
    }

    // ② 새 글자가 끝난 바로 오른쪽 칸이 꼬리면, 그 꼬리의 왼쪽 절반을 지금 덮어쓰므로 꼬리도 빈칸으로 바꾼다
    const Point after{pos.x + glyphColumns, pos.y};
    if (after.x < m_width && m_cells[indexOf(after)].isTail())
    {
        m_cells[indexOf(after)] = ScreenCell();
    }

    // ③ 글자를 쓴다. 2열 글자면 오른쪽 칸을 꼬리로 표시한다
    m_cells[indexOf(pos)] = ScreenCell(glyph, color, false);
    if (glyphColumns == 2)
    {
        m_cells[indexOf(Point{pos.x + 1, pos.y})] = ScreenCell("", color, true);
    }
}
