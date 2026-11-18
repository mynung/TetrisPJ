#pragma once
#include <chrono>
#include <deque>
#include <string>

#include "../common/GameTypes.h"

// 알림 한 줄 ("파손! -50", "컨베이어 속도 UP!" ...)
struct Notice
{
    std::string text;
    Color color = Color::Gray;
    std::chrono::milliseconds timeLeft{0};
};

// HUD 알림 영역. 최근 알림 몇 개만 정해진 시간 동안 보여준다.
// 알림을 보내는 쪽(점수 계산, 기믹)은 화면 위치를 모르고 post만 한다.
class NoticeBoard
{
public:
    static constexpr std::chrono::milliseconds kLifetime{2000};   // 각 알림 2초 유지
    static constexpr std::size_t kMaxShown = 2;                     // 최근 2개

    void post(std::string text, Color color);
    void update(std::chrono::milliseconds dt);   // 시간이 다 된 알림을 지운다
    void clear();

    const std::deque<Notice>& notices() const { return m_notices; }   // 오래된 것부터

private:
    std::deque<Notice> m_notices;
};
