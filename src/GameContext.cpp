#include "GameContext.h"

#include <stdexcept>

GameContext::GameContext()
    : stages(createStoryStages())
    , workLog(static_cast<int>(stages.size()))   // stages가 먼저 선언되어 있어 먼저 만들어진다
    , sound()
    , rng(std::random_device{}())
{
}

const Stage& GameContext::stage(int day) const
{
    if (day < 1 || day > dayCount())
    {
        throw std::out_of_range("GameContext::stage: 없는 근무일");
    }
    return stages[static_cast<std::size_t>(day - 1)];
}
