#include "TextEffect.h"

#include <stdexcept>

#include "ScreenBuffer.h"   // glyphBytes: 글자 하나가 몇 바이트인가

TextEffect::TextEffect(int intervalMs)
    : m_intervalMs(intervalMs)
{
    if (intervalMs <= 0)
    {
        throw std::invalid_argument("TextEffect: 글자 간격은 0보다 커야 한다");
    }
}

void TextEffect::start(const std::string& text)
{
    m_text = text;
    m_visibleBytes = 0;
    m_elapsedMs = 0;
}

void TextEffect::update(int dtMs)
{
    m_elapsedMs += dtMs;
    while (m_elapsedMs >= m_intervalMs && !isFinished())
    {
        m_elapsedMs -= m_intervalMs;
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

std::string TextEffect::visibleText() const
{
    return m_text.substr(0, m_visibleBytes);
}
