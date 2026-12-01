#include "GameContext.h"

#include <cstdlib>    // srand
#include <ctime>      // time
#include <stdexcept>

#include "story/Script.h"

GameContext::GameContext()
    : stages(createStoryStages())                // 스테이지 수치 검사는 Stage 생성자가 한다
    , workLog(static_cast<int>(stages.size()))   // stages가 먼저 선언되어 있어 먼저 만들어진다
    , sound()
{
    Script::validate(dayCount());   // 날마다 시작·클리어·실패 대사가 다 있는지 시작할 때 확인

    // 난수 씨앗은 게임 시작 때 한 번만 (원본과 같은 rand() 방식)
    srand(static_cast<unsigned>(time(nullptr)));
}

long long GameContext::totalWage() const
{
    long long sum = 0;
    for (int day = 1; day <= dayCount(); ++day)
    {
        sum += WorkLog::wage(workLog.day(day), stage(day).baseWage());
    }
    return sum;
}

const Stage& GameContext::stage(int day) const
{
    if (day < 1 || day > dayCount())
    {
        throw std::out_of_range("GameContext::stage: 없는 근무일");
    }
    return stages[day - 1];
}
