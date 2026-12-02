#pragma once
#include <deque>
#include <string>

#include "../common/GameTypes.h"

// 알림 한 줄
struct Notice
{
    std::string text;
    Color color = Color::Gray;
    int timeLeftMs = 0;
};

// HUD 알림 영역. 최근 알림 몇 개를 잠깐 보여 준다
class NoticeBoard
{
public:
    static constexpr int kLifetimeMs = 2000;
    static constexpr int kMaxShown = 3;        // HUD 알림 자리가 3줄

    void post(const std::string& text, Color color);
    void update(int dtMs);
    void clear();

    const std::deque<Notice>& notices() const { return m_notices; }   // 오래된 것부터

private:
    std::deque<Notice> m_notices;   // [12주] 앞에서 빼고 뒤에 넣으므로 deque
};
