#include "LineCountCondition.h"

#include <stdexcept>

#include "../render/TextUtil.h"

LineCountCondition::LineCountCondition(int targetLines, int parTimeMs)
    : m_targetLines(targetLines)
    , m_parTimeMs(parTimeMs)
{
    if (targetLines < 1)
    {
        throw std::invalid_argument("LineCountCondition: 목표 단 수는 1 이상이어야 한다");
    }
    if (parTimeMs < 0)
    {
        throw std::invalid_argument("LineCountCondition: 기준 시간은 음수일 수 없다");
    }
}

bool LineCountCondition::isCleared(const StageProgress& progress) const
{
    // 한 번에 여러 줄을 지우면 목표를 건너뛸 수 있어 >=로 본다
    return progress.clearedLines >= m_targetLines;
}

std::string LineCountCondition::describe() const
{
    return std::to_string(m_targetLines) + "단 적재";
}

std::string LineCountCondition::bonusRule() const
{
    if (m_parTimeMs == 0)
    {
        return "";
    }
    return formatDuration(m_parTimeMs) + " 안에 끝내면 남은 1초당 " + TextUtil::formatNumber(kTimeBonusPerSecond) + "원";
}

int LineCountCondition::targetLines() const
{
    return m_targetLines;
}

int LineCountCondition::remainingLines(const StageProgress& progress) const
{
    // 목표를 넘겨도 0에서 멈춘다
    const int left = m_targetLines - progress.clearedLines;
    return left > 0 ? left : 0;
}

int LineCountCondition::clearBonus(const StageProgress& progress) const
{
    const int leftMs = m_parTimeMs - progress.elapsedMs;
    if (leftMs <= 0)
    {
        return 0;
    }
    return leftMs / 1000 * kTimeBonusPerSecond;
}
