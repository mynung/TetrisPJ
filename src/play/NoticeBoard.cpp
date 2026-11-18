#include "NoticeBoard.h"

void NoticeBoard::post(std::string text, Color color)
{
    m_notices.push_back(Notice{std::move(text), color, kLifetime});
    while (m_notices.size() > kMaxShown)
    {
        m_notices.pop_front();
    }
}

void NoticeBoard::update(std::chrono::milliseconds dt)
{
    for (Notice& notice : m_notices)
    {
        notice.timeLeft -= dt;
    }
    while (!m_notices.empty() && m_notices.front().timeLeft.count() <= 0)
    {
        m_notices.pop_front();
    }
}

void NoticeBoard::clear()
{
    m_notices.clear();
}
