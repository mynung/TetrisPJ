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

bool ClearCondition::hasTimeLimit() const
{
    return false;
}

int ClearCondition::timeLeftMs(const StageProgress& /*progress*/) const
{
    return 0;
}

int ClearCondition::clearBonus(const StageProgress& /*progress*/) const
{
    return 0;
}
