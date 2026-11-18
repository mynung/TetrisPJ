#include "TimeLimitCondition.h"

#include <stdexcept>

TimeLimitCondition::TimeLimitCondition(std::unique_ptr<ClearCondition> inner, std::chrono::milliseconds limit)
    : m_inner(std::move(inner))
    , m_limit(limit)
{
    if (!m_inner)
    {
        throw std::invalid_argument("TimeLimitCondition: 안쪽 조건이 없다");
    }
    if (limit.count() <= 0)
    {
        throw std::invalid_argument("TimeLimitCondition: 제한 시간은 0보다 커야 한다");
    }
}

bool TimeLimitCondition::isCleared(const StageProgress& progress) const
{
    return progress.elapsed < m_limit && m_inner->isCleared(progress);
}

bool TimeLimitCondition::isFailed(const StageProgress& progress) const
{
    if (m_inner->isFailed(progress))
    {
        return true;
    }
    return progress.elapsed >= m_limit && !m_inner->isCleared(progress);
}

std::string_view TimeLimitCondition::failReason(const StageProgress& progress) const
{
    if (m_inner->isFailed(progress))
    {
        return m_inner->failReason(progress);
    }
    return "시간 초과";
}

int TimeLimitCondition::targetLines() const
{
    return m_inner->targetLines();
}

int TimeLimitCondition::remainingLines(const StageProgress& progress) const
{
    return m_inner->remainingLines(progress);
}

std::optional<std::chrono::milliseconds> TimeLimitCondition::timeLeft(const StageProgress& progress) const
{
    const std::chrono::milliseconds left = m_limit - progress.elapsed;
    return left.count() > 0 ? left : std::chrono::milliseconds{0};
}

int TimeLimitCondition::clearBonus(const StageProgress& progress) const
{
    const auto secondsLeft = std::chrono::duration_cast<std::chrono::seconds>(*timeLeft(progress)).count();
    return m_inner->clearBonus(progress) + static_cast<int>(secondsLeft) * kBonusPerSecond;
}
