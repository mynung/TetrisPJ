#pragma once
#include <chrono>
#include <optional>
#include <string>

// 플레이어가 한 행동 (튜토리얼 진행 판정용)
enum class TutorialAction
{
    Move,        // ← →
    Rotate,      // ↑
    SoftDrop,    // ↓
    HardDrop,    // Space
    LineClear    // 줄 삭제
};

// 1일차 튜토리얼 팁. 게임을 멈추지 않고 알림 영역에 "오 선배"의 한마디로 띄운다.
// 플레이어가 지금 팁에서 말한 행동을 해내면 다음 팁으로 넘어간다.
class TutorialGuide
{
public:
    static constexpr std::chrono::milliseconds kLastTipTime{5000};   // 마지막 팁은 5초 뒤 사라짐

    // enabled가 false면 아무 팁도 보여주지 않는다. targetLines는 마지막 팁("N단까지 가 보자")에 쓴다
    TutorialGuide(bool enabled, int targetLines);

    void onAction(TutorialAction action);
    void update(std::chrono::milliseconds dt);

    // 지금 보여줄 팁. 없으면 nullopt
    std::optional<std::string> currentTip() const;

private:
    bool m_isEnabled;
    int m_targetLines;
    int m_step = 0;
    std::chrono::milliseconds m_lastTipShown{0};
};
