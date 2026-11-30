#include "TutorialGuide.h"

#include <array>

// 단계마다 보여 줄 말과, 다음 단계로 넘어가려면 해야 하는 행동 (1일차 튜토리얼 팁)
struct Tip
{
    const char* text;
    TutorialAction action;
};

constexpr std::array<Tip, 5> kTips = {{   // [12주] 개수가 타입에 들어 있다
    {"← → 로 박스를 옮겨 봐.", TutorialAction::Move},
    {"↑ 로 돌릴 수 있어.", TutorialAction::Rotate},
    {"↓ 로 천천히 내려.", TutorialAction::SoftDrop},
    {"급하면 Space! 한 번에 내려가.", TutorialAction::HardDrop},
    {"한 단을 꽉 채우면 출고야!", TutorialAction::LineClear},
}};
constexpr int kTipCount = static_cast<int>(kTips.size());   // 이 다음 단계가 마지막 응원 팁

TutorialGuide::TutorialGuide(bool enabled, int targetLines)
    : m_isEnabled(enabled)
    , m_targetLines(targetLines)
{
}

void TutorialGuide::onAction(TutorialAction action)
{
    if (m_isEnabled && m_step < kTipCount && kTips[m_step].action == action)
    {
        ++m_step;
    }
}

void TutorialGuide::update(int dtMs)
{
    if (m_isEnabled && m_step == kTipCount)
    {
        m_lastTipShownMs += dtMs;
    }
}

std::string TutorialGuide::currentTip() const
{
    if (!m_isEnabled)
    {
        return "";
    }
    if (m_step < kTipCount)
    {
        return kTips[m_step].text;
    }
    if (m_lastTipShownMs < kLastTipTimeMs)
    {
        return "좋아, 이대로 " + std::to_string(m_targetLines) + "단까지 가 보자.";
    }
    return "";
}
