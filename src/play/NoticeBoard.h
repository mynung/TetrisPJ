#pragma once
#include <deque>
#include <string>

#include "../common/GameTypes.h"

// 알림 한 줄 ("파손! -500원", "컨베이어 속도 UP!" ...)
struct Notice
{
    std::string text;
    Color color = Color::Gray;
    int timeLeftMs = 0;
};

// HUD 알림 영역. 최근 알림 몇 개만 정해진 시간 동안 보여 준다.
// 알림을 보내는 쪽(PlayScene, 기믹)은 화면 위치를 모르고 post만 한다.
class NoticeBoard
{
public:
    static constexpr int kLifetimeMs = 2000;   // 각 알림 2초 유지
    static constexpr int kMaxShown = 3;        // 최근 3개 (HUD 알림 자리가 3줄)

    void post(const std::string& text, Color color);
    void update(int dtMs);   // 시간이 다 된 알림을 지운다
    void clear();            // 판이 끝날 때 남은 알림을 모두 지운다

    const std::deque<Notice>& notices() const { return m_notices; }   // 오래된 것부터

private:
    std::deque<Notice> m_notices;   // [12주] deque: 앞(오래된 것)에서 빼고 뒤에 넣는 일이 많아 vector 대신 쓴다
};
