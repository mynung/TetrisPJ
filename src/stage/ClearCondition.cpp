#include "ClearCondition.h"

// 대부분의 조건이 그대로 쓰는 기본 동작. 필요한 조건만 다시 정의(override)한다.

bool ClearCondition::isFailed(const StageProgress& /*progress*/) const
{
    return false;
}

std::string ClearCondition::failReason(const StageProgress& /*progress*/) const
{
    return "목표 미달";
}

std::string ClearCondition::bonusRule() const
{
    return "";
}

bool ClearCondition::hasTimeLimit() const
{
    return false;
}

int ClearCondition::timeLeftMs(const StageProgress& /*progress*/) const
{
    return 0;
}

int ClearCondition::breakLimit() const
{
    return 0;
}

int ClearCondition::clearBonus(const StageProgress& /*progress*/) const
{
    return 0;
}

std::string ClearCondition::formatDuration(int ms)
{
    const int totalSeconds = ms / 1000;
    const int minutes = totalSeconds / 60;
    const int seconds = totalSeconds % 60;
    if (minutes == 0)
    {
        return std::to_string(seconds) + "초";
    }
    if (seconds == 0)
    {
        return std::to_string(minutes) + "분";
    }
    return std::to_string(minutes) + "분 " + std::to_string(seconds) + "초";
}
