#include "TutorialGuide.h"

#include <array>
#include <string_view>

namespace
{
    // 단계마다 보여줄 말과, 다음 단계로 넘어가려면 해야 하는 행동 (기획안 "1일차 튜토리얼 팁")
    struct Tip
    {
        std::string_view text;
        TutorialAction action;
    };

    constexpr std::array<Tip, 5> kTips{{
        {"← → 로 박스를 옮겨 봐.", TutorialAction::Move},
        {"↑ 로 돌릴 수 있어.", TutorialAction::Rotate},
        {"↓ 로 천천히 내려.", TutorialAction::SoftDrop},
        {"급하면 Space! 한 번에 내려가.", TutorialAction::HardDrop},
        {"한 단을 꽉 채우면 출고야!", TutorialAction::LineClear},
    }};

    constexpr int kLastStep = static_cast<int>(kTips.size());   // 마지막 응원 팁 단계
}

TutorialGuide::TutorialGuide(bool enabled, int targetLines)
    : m_isEnabled(enabled)
    , m_targetLines(targetLines)
{
}

void TutorialGuide::onAction(TutorialAction action)
{
    if (!m_isEnabled || m_step >= kLastStep)
    {
        return;
    }
    if (kTips[static_cast<std::size_t>(m_step)].action == action)
    {
        ++m_step;
    }
}

void TutorialGuide::update(std::chrono::milliseconds dt)
{
    if (m_isEnabled && m_step == kLastStep)
    {
        m_lastTipShown += dt;
    }
}

std::optional<std::string> TutorialGuide::currentTip() const
{
    if (!m_isEnabled)
    {
        return std::nullopt;
    }
    if (m_step < kLastStep)
    {
        return std::string(kTips[static_cast<std::size_t>(m_step)].text);
    }
    if (m_lastTipShown < kLastTipTime)
    {
        return "좋아, 이대로 " + std::to_string(m_targetLines) + "단까지 가 보자.";
    }
    return std::nullopt;
}
