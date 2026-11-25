#include "LineCountCondition.h"

#include <stdexcept>

#include "../render/TextUtil.h"

LineCountCondition::LineCountCondition(int targetLines, int parTimeMs)
    : m_targetLines(targetLines)
    , m_parTimeMs(parTimeMs)
{
    // 잘못된 값으로 객체가 만들어지면 "0단 출고하면 클리어"처럼 이상하게 동작한다.
    // 생성 시점에 막아 두면 이후 코드는 m_targetLines가 항상 1 이상이라고 믿고 쓸 수 있다.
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
    // 원본은 clear_line == lines (같을 때만) 이었다.
    // 박스 하나로 두 줄 이상을 한 번에 지우면 lines가 목표를 건너뛰어 영원히 클리어되지 않는 버그가 있어 >=로 고쳤다.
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
    // 목표를 넘겨 지운 경우 음수가 표시되지 않도록 0에서 멈춘다.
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
    return leftMs / 1000 * kTimeBonusPerSecond;   // 남은 초(버림) × 200원
}
