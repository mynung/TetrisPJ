#include "NoticeBoard.h"

void NoticeBoard::post(const std::string& text, Color color)
{
    Notice notice;
    notice.text = text;
    notice.color = color;
    notice.timeLeftMs = kLifetimeMs;
    m_notices.push_back(notice);

    // 가장 오래된 것부터 지워서 최근 kMaxShown개만 남긴다
    while (static_cast<int>(m_notices.size()) > kMaxShown)
    {
        m_notices.erase(m_notices.begin());
    }
}

void NoticeBoard::update(int dtMs)
{
    for (Notice& notice : m_notices)
    {
        notice.timeLeftMs -= dtMs;
    }
    // 앞쪽(오래된 것)부터 시간이 다 된 알림을 지운다
    while (!m_notices.empty() && m_notices.front().timeLeftMs <= 0)
    {
        m_notices.erase(m_notices.begin());
    }
}

void NoticeBoard::clear()
{
    m_notices.clear();
}
