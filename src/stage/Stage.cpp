#include "Stage.h"

#include <array>
#include <stdexcept>
#include <utility>

#include "LineCountCondition.h"

Stage::Stage(std::chrono::milliseconds dropInterval,
             int stickRate,
             std::unique_ptr<ClearCondition> clearCondition)
    : m_dropInterval(dropInterval)
    , m_stickRate(stickRate)
    , m_clearCondition(std::move(clearCondition))  // unique_ptr는 복사가 안 되므로 소유권을 옮겨 받는다
{
    if (dropInterval.count() <= 0)
    {
        throw std::invalid_argument("Stage: 낙하 간격은 0보다 커야 한다");
    }
    if (stickRate < 0 || stickRate > 99)
    {
        throw std::invalid_argument("Stage: 막대 확률은 0~99 사이여야 한다");
    }
    // clearCondition()이 항상 역참조할 수 있도록 생성 시점에 nullptr을 막는다.
    if (!m_clearCondition)
    {
        throw std::invalid_argument("Stage: 클리어 조건이 없다");
    }
}

namespace   // 이 파일 안에서만 쓰는 값: 다른 .cpp에서 보이지 않게 한다
{
    // 원본 main 루프의 한 프레임 (Sleep(15)). 프레임 수로 적힌 원본 speed를 시간으로 바꿀 때 쓴다.
    constexpr std::chrono::milliseconds kOriginalFrame{ 15 };

    // 원본 마지막 스테이지의 clear_line. 사실상 끝나지 않는 스테이지라는 뜻이다.
    constexpr int kFinalStageLines = 99999;

    // 원본 init()의 표를 그대로 옮겼다. 리팩토링 전후 값 비교가 쉽도록 원본 단위(프레임 수)를 유지한다.
    struct OriginalStageData
    {
        int speedFrames;
        int stickRate;
        int clearLines;
    };

    constexpr std::array<OriginalStageData, 10> kOriginalStages{ {
        { 40, 20, 20 },
        { 38, 18, 20 },
        { 35, 18, 20 },
        { 30, 17, 20 },
        { 25, 16, 20 },
        { 20, 14, 20 },
        { 15, 14, 20 },
        { 10, 13, 20 },
        {  6, 12, 20 },
        {  4, 11, kFinalStageLines },
    } };
}

std::vector<Stage> createOriginalStages()
{
    std::vector<Stage> stages;
    stages.reserve(kOriginalStages.size());

    for (const OriginalStageData& data : kOriginalStages)
    {
        // Stage는 unique_ptr 멤버 때문에 복사가 안 되므로, vector 안에서 바로 생성(emplace)한다.
        stages.emplace_back(kOriginalFrame * data.speedFrames,
                            data.stickRate,
                            std::make_unique<LineCountCondition>(data.clearLines));
    }
    return stages;
}
