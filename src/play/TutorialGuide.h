#pragma once
#include <string>

// 튜토리얼 진행 판정용 행동
enum class TutorialAction
{
    Move,        // ← →
    Rotate,      // ↑
    SoftDrop,    // ↓
    HardDrop,    // Space
    LineClear    // 줄 삭제
};

// 1일차 튜토리얼 팁. 말한 행동을 해내면 다음 팁으로
class TutorialGuide
{
public:
    static constexpr int kLastTipTimeMs = 5000;

    // enabled가 false면 팁을 안 보여 준다
    TutorialGuide(bool enabled, int targetLines);

    void onAction(TutorialAction action);
    void update(int dtMs);

    // 지금 보여 줄 팁 (없으면 빈 문자열)
    std::string currentTip() const;

private:
    bool m_isEnabled;
    int m_targetLines;
    int m_step = 0;
    int m_lastTipShownMs = 0;
};
