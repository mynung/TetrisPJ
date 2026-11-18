#include "TextEffect.h"

#include <stdexcept>

#include "ScreenBuffer.h"   // glyphBytes: 글자 하나가 몇 바이트인가

TextEffect::TextEffect(std::chrono::milliseconds interval)
    : m_interval(interval)
{
    if (interval.count() <= 0)
    {
        throw std::invalid_argument("TextEffect: 글자 간격은 0보다 커야 한다");
    }
}

void TextEffect::start(std::string_view text)
{
    m_text.assign(text);
    m_visibleBytes = 0;
    m_elapsed = std::chrono::milliseconds{0};
}

void TextEffect::update(std::chrono::milliseconds dt)
{
    m_elapsed += dt;
    while (m_elapsed >= m_interval && !isFinished())
    {
        m_elapsed -= m_interval;
        m_visibleBytes += ScreenBuffer::glyphBytes(m_text, m_visibleBytes);   // 한 글자 = 1~4바이트
    }
}

void TextEffect::finish()
{
    m_visibleBytes = m_text.length();
}

bool TextEffect::isFinished() const
{
    return m_visibleBytes >= m_text.length();
}

std::string_view TextEffect::visibleText() const
{
    return std::string_view(m_text).substr(0, m_visibleBytes);
}
