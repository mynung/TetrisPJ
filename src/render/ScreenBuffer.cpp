#include "ScreenBuffer.h"

#include <algorithm>   // [14주] std::find

#include <stdexcept>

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
        m_cells.push_back(ScreenCell());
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
    for (ScreenCell& cell : m_cells)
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
    if (at(pos).isTail() || pos.x + 1 >= m_width)
    {
        return false;
    }
    return at(Point{pos.x + 1, pos.y}).isTail();
}

bool ScreenBuffer::isUtf8Build()
{
    // sizeof는 끝의 0을 포함한다 (UTF-8이면 4, CP949면 3)
    return sizeof("가") == 4;
}

std::size_t ScreenBuffer::glyphBytes(const std::string& text, std::size_t index)
{
    if (index >= text.length())
    {
        return 0;
    }

    const unsigned char first = static_cast<unsigned char>(text[index]);
    std::size_t bytes = 1;                  // ASCII 1바이트
    if (first >= 0x80)
    {
        if (isUtf8Build())
        {
            // UTF-8은 첫 바이트로 글자 길이를 안다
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
            // 글자 중간 바이트(깨진 문자열)는 1바이트로 넘긴다
        }
        else
        {
            bytes = 2;                      // CP949 2바이트 글자
        }
    }

    const std::size_t remaining = text.length() - index;
    if (bytes > remaining)
    {
        bytes = remaining;                  // 끝에서 잘린 글자
    }
    return bytes;
}

void ScreenBuffer::setNarrowGlyphs(const std::vector<std::string>& glyphs)
{
    m_narrowGlyphs = glyphs;
}

int ScreenBuffer::columnsAt(const std::string& text, std::size_t index) const
{
    const int columns = glyphWidth(text, index);
    if (columns != 2 || m_narrowGlyphs.empty())
    {
        return columns;
    }
    const std::string glyph = text.substr(index, glyphBytes(text, index));
    // [14주] find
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
        return;                             // 화면 위, 아래 밖 줄은 버린다
    }

    int x = pos.x;
    std::size_t index = 0;
    while (index < text.length())
    {
        const std::size_t bytes = glyphBytes(text, index);
        const unsigned char first = static_cast<unsigned char>(text[index]);
        if (first < 0x20 || first == 0x7F)  // 제어 문자는 찍지 않는다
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
        // 오른쪽 아래 끝 칸에 쓰면 콘솔이 한 줄 밀리므로 그 칸은 버린다
        const bool touchesCorner = (pos.y == m_height - 1) && (x + glyphColumns == m_width);
        if (insideLeft && insideRight && !touchesCorner)
        {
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
    // 2열 글자의 꼬리 칸에 쓰면 왼쪽 절반을 지운다
    if (m_cells[indexOf(pos)].isTail() && pos.x > 0)
    {
        m_cells[indexOf(Point{pos.x - 1, pos.y})] = ScreenCell();
    }

    // 새 글자 바로 오른쪽이 꼬리면 그것도 지운다
    const Point after{pos.x + glyphColumns, pos.y};
    if (after.x < m_width && m_cells[indexOf(after)].isTail())
    {
        m_cells[indexOf(after)] = ScreenCell();
    }

    // 글자를 쓰고, 2열이면 오른쪽 칸을 꼬리로
    m_cells[indexOf(pos)] = ScreenCell(glyph, color, false);
    if (glyphColumns == 2)
    {
        m_cells[indexOf(Point{pos.x + 1, pos.y})] = ScreenCell("", color, true);
    }
}
