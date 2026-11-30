#include "Renderer.h"

#include "ScreenBuffer.h"   // 기본 글자 폭 규칙 (glyphWidth·glyphBytes)

void Renderer::fillRect(Point pos, int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }

    const std::string blank(static_cast<std::size_t>(width), ' ');
    for (int row = 0; row < height; ++row)
    {
        drawText(Point{pos.x, pos.y + row}, blank, Color::Gray);
    }
}

int Renderer::glyphColumns(const std::string& text) const
{
    int columns = 0;
    std::size_t index = 0;
    while (index < text.length())
    {
        columns += ScreenBuffer::glyphWidth(text, index);
        index += ScreenBuffer::glyphBytes(text, index);
    }
    return columns;
}

void Renderer::drawFrame(Point pos, int width, int height, Color color)
{
    // 테두리 기호가 실제로 몇 열로 그려지는지(콘솔마다 1열 또는 2열)에 맞춰 칸을 채운다
    const int corner = glyphColumns("┏");
    const int line = glyphColumns("━");
    const int side = glyphColumns("┃");
    if (line > 1)
    {
        width -= width % line;                    // 2열 기호로만 채우므로 폭을 짝수로 맞춘다
    }
    if (width < 2 * corner || height < 2)         // 모서리 두 개도 들어가지 않는 크기
    {
        return;
    }

    std::string edge;                             // 위·아래 가로선 (모서리 사이)
    for (int used = 2 * corner; used + line <= width; used += line)
    {
        edge += "━";
    }

    drawText(pos, "┏" + edge + "┓", color);
    for (int row = 1; row < height - 1; ++row)
    {
        drawText(Point{pos.x, pos.y + row}, "┃", color);
        drawText(Point{pos.x + width - side, pos.y + row}, "┃", color);
    }
    drawText(Point{pos.x, pos.y + height - 1}, "┗" + edge + "┛", color);
}

void Renderer::drawBlock(Point pos, const std::string& glyph, Color color)
{
    // 기호는 칸마다 하나만 찍는다. 1열로 그려지는 콘솔이면 공백을 붙여 2열을 채운다 ("■ ").
    // 같은 기호를 두 번 찍으면("■■") 한 칸이 두 칸처럼 보이고, 바탕색으로 칠하면 같은 색 칸이 한 덩어리가 됐다
    std::string text = glyph;
    for (int used = glyphColumns(glyph); used < kCellWidth; ++used)
    {
        text += ' ';
    }
    drawText(pos, text, color);
}

void Renderer::drawCentered(int y, const std::string& text, Color color)
{
    drawCentered(0, kScreenWidth, y, text, color);
}

void Renderer::drawCentered(int left, int width, int y, const std::string& text, Color color)
{
    const int gap = width - glyphColumns(text);
    drawText(Point{gap > 0 ? left + gap / 2 : left, y}, text, color);
}

void Renderer::drawCell(Point origin, Point cell, const std::string& glyph, Color color)
{
    if (cell.x < 0 || cell.y < 0)
    {
        return;
    }
    drawBlock(Point{origin.x + cell.x * kCellWidth, origin.y + cell.y}, glyph, color);
}
