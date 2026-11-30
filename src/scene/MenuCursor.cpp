#include "MenuCursor.h"

#include <stdexcept>

MenuCursor::MenuCursor(int count, int start)
    : m_count(count)
    , m_index(start)
{
    if (count < 1 || start < 0 || start >= count)
    {
        throw std::invalid_argument("MenuCursor: 항목 수는 1 이상, 처음 위치는 항목 안");
    }
}

void MenuCursor::moveUp()
{
    m_index = (m_index + m_count - 1) % m_count;   // 0에서 올라가면 count-1 (음수가 되지 않게 count를 더한다)
}

void MenuCursor::moveDown()
{
    m_index = (m_index + 1) % m_count;
}

void MenuCursor::select(int index)
{
    if (index < 0 || index >= m_count)
    {
        throw std::out_of_range("MenuCursor::select: 없는 항목");
    }
    m_index = index;
}
