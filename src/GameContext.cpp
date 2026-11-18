#include "GameContext.h"

#include <stdexcept>

#include "story/Script.h"

GameContext::GameContext()
    : stages(createStoryStages())                // 스테이지 수치 검사는 Stage 생성자가 한다
    , workLog(static_cast<int>(stages.size()))   // stages가 먼저 선언되어 있어 먼저 만들어진다
    , sound()
    , rng(std::random_device{}())
{
    script::validate(dayCount());   // 날마다 시작·클리어·실패 대사가 다 있는지 시작할 때 확인
}

const Stage& GameContext::stage(int day) const
{
    if (day < 1 || day > dayCount())
    {
        throw std::out_of_range("GameContext::stage: 없는 근무일");
    }
    return stages[static_cast<std::size_t>(day - 1)];
}
