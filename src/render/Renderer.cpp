#include "Renderer.h"

void Renderer::fillRect(Point pos, int width, int height)
{
    if (width <= 0 || height <= 0)
    {
        return;
    }

    const std::string blank(static_cast<std::size_t>(width), ' ');   // 공백 width개
    for (int row = 0; row < height; ++row)
    {
        drawText(Point{pos.x, pos.y + row}, blank, Color::Gray);
    }
}

void Renderer::drawFrame(Point pos, int width, int height, Color color)
{
    width -= width % kCellWidth;                  // 2열 글자로만 채우므로 폭을 짝수로 맞춘다
    if (width < 2 * kCellWidth || height < 2)     // 모서리 두 개도 들어가지 않는 크기
    {
        return;
    }

    std::string line;                             // 위·아래 가로선 (모서리 사이)
    for (int i = 0; i < width / kCellWidth - 2; ++i)
    {
        line += "━";
    }

    drawText(pos, "┏" + line + "┓", color);
    for (int row = 1; row < height - 1; ++row)
    {
        drawText(Point{pos.x, pos.y + row}, "┃", color);
        drawText(Point{pos.x + width - kCellWidth, pos.y + row}, "┃", color);
    }
    drawText(Point{pos.x, pos.y + height - 1}, "┗" + line + "┛", color);
}

void Renderer::drawCell(Point origin, Point cell, const std::string& glyph, Color color)
{
    if (cell.x < 0 || cell.y < 0)
    {
        return;
    }
    drawText(Point{origin.x + cell.x * kCellWidth, origin.y + cell.y}, glyph, color);
}
