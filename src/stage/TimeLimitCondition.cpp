#include "TimeLimitCondition.h"

#include <stdexcept>

#include "../render/TextUtil.h"

TimeLimitCondition::TimeLimitCondition(std::unique_ptr<ClearCondition> inner, int limitMs)
    : m_inner(std::move(inner))
    , m_limitMs(limitMs)
{
    if (!m_inner)
    {
        throw std::invalid_argument("TimeLimitCondition: 안쪽 조건이 없다");
    }
    if (limitMs <= 0)
    {
        throw std::invalid_argument("TimeLimitCondition: 제한 시간은 0보다 커야 한다");
    }
}

bool TimeLimitCondition::isCleared(const StageProgress& progress) const
{
    return progress.elapsedMs < m_limitMs && m_inner->isCleared(progress);
}

bool TimeLimitCondition::isFailed(const StageProgress& progress) const
{
    if (m_inner->isFailed(progress))
    {
        return true;
    }
    // isCleared의 반대 조건으로 둔다: 시간이 다 됐으면 목표를 채웠어도 클리어가 아니므로 실패.
    // (예전에는 "시간 끝 + 목표 달성"이면 클리어도 실패도 아니어서 판이 끝나지 않았다)
    return progress.elapsedMs >= m_limitMs;
}

std::string TimeLimitCondition::failReason(const StageProgress& progress) const
{
    if (m_inner->isFailed(progress))
    {
        return m_inner->failReason(progress);
    }
    return "시간 초과";
}

std::string TimeLimitCondition::describe() const
{
    return formatDuration(m_limitMs) + " 안에 " + m_inner->describe();
}

std::string TimeLimitCondition::bonusRule() const
{
    return "남은 시간 1초당 " + TextUtil::formatNumber(kTimeBonusPerSecond) + "원";
}

int TimeLimitCondition::targetLines() const
{
    return m_inner->targetLines();
}

int TimeLimitCondition::remainingLines(const StageProgress& progress) const
{
    return m_inner->remainingLines(progress);
}

bool TimeLimitCondition::hasTimeLimit() const
{
    return true;
}

int TimeLimitCondition::timeLeftMs(const StageProgress& progress) const
{
    const int left = m_limitMs - progress.elapsedMs;
    return left > 0 ? left : 0;
}

int TimeLimitCondition::breakLimit() const
{
    return m_inner->breakLimit();
}

int TimeLimitCondition::clearBonus(const StageProgress& progress) const
{
    const int secondsLeft = timeLeftMs(progress) / 1000;   // 남은 초 (버림)
    return m_inner->clearBonus(progress) + secondsLeft * kTimeBonusPerSecond;
}
