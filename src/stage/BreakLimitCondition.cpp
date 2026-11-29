#include "BreakLimitCondition.h"

#include <stdexcept>

BreakLimitCondition::BreakLimitCondition(std::unique_ptr<ClearCondition> inner, int maxBreaks)
    : m_inner(std::move(inner))
    , m_maxBreaks(maxBreaks)
{
    if (!m_inner)
    {
        throw std::invalid_argument("BreakLimitCondition: 안쪽 조건이 없다");
    }
    if (maxBreaks < 0)
    {
        throw std::invalid_argument("BreakLimitCondition: 파손 한도는 음수일 수 없다");
    }
}

bool BreakLimitCondition::isCleared(const StageProgress& progress) const
{
    return progress.breaks <= m_maxBreaks && m_inner->isCleared(progress);
}

bool BreakLimitCondition::isFailed(const StageProgress& progress) const
{
    return progress.breaks > m_maxBreaks || m_inner->isFailed(progress);
}

std::string BreakLimitCondition::failReason(const StageProgress& progress) const
{
    if (progress.breaks > m_maxBreaks)
    {
        return "파손 클레임";
    }
    return m_inner->failReason(progress);
}

std::string BreakLimitCondition::describe() const
{
    return m_inner->describe() + " (파손 " + std::to_string(m_maxBreaks) + "회까지)";
}

std::string BreakLimitCondition::bonusRule() const
{
    return m_inner->bonusRule();
}

int BreakLimitCondition::targetLines() const
{
    return m_inner->targetLines();
}

int BreakLimitCondition::remainingLines(const StageProgress& progress) const
{
    return m_inner->remainingLines(progress);
}

bool BreakLimitCondition::hasTimeLimit() const
{
    return m_inner->hasTimeLimit();
}

int BreakLimitCondition::timeLeftMs(const StageProgress& progress) const
{
    return m_inner->timeLeftMs(progress);
}

int BreakLimitCondition::breakLimit() const
{
    return m_maxBreaks;
}

int BreakLimitCondition::clearBonus(const StageProgress& progress) const
{
    return m_inner->clearBonus(progress);
}
