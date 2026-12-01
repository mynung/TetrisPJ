#include "Stage.h"

#include <stdexcept>

#include "LineCountCondition.h"
#include "TimeLimitCondition.h"
#include "../gimmick/ConveyorRushGimmick.h"
#include "../gimmick/SupervisorGimmick.h"

Stage::Stage(StageInfo info, std::unique_ptr<ClearCondition> clearCondition, std::vector<std::unique_ptr<Gimmick>> gimmicks)
    : m_info(info)
    , m_factory(info.stickRate, info.mix, info.thawMs)   // 확률·비율·녹는 시간 검사는 BoxFactory가 한다
    , m_clearCondition(std::move(clearCondition))
    , m_gimmicks(std::move(gimmicks))       // unique_ptr는 복사가 안 되므로 소유권을 옮겨 받는다
{
    if (m_info.day < 1)
    {
        throw std::invalid_argument("Stage: 근무일 번호는 1 이상");
    }
    if (m_info.name.empty())
    {
        throw std::invalid_argument("Stage: 근무일 이름이 비어 있다");
    }
    if (m_info.dropIntervalMs <= 0)
    {
        throw std::invalid_argument("Stage: 낙하 간격은 0보다 커야 한다");
    }
    if (m_info.baseWage < 0)
    {
        throw std::invalid_argument("Stage: 기본 일당은 음수일 수 없다");
    }
    // clearCondition()이 항상 역참조할 수 있도록 생성 시점에 nullptr을 막는다.
    if (!m_clearCondition)
    {
        throw std::invalid_argument("Stage: 클리어 조건이 없다");
    }
    for (const auto& gimmick : m_gimmicks)
    {
        if (!gimmick)
        {
            throw std::invalid_argument("Stage: 비어 있는 기믹");
        }
    }
}

std::string Stage::title() const
{
    return std::to_string(m_info.day) + "일차 · " + m_info.name;
}

std::vector<std::unique_ptr<Gimmick>> Stage::createGimmicks() const
{
    std::vector<std::unique_ptr<Gimmick>> result;
    for (const auto& prototype : m_gimmicks)
    {
        result.push_back(prototype->clone());   // 어떤 기믹인지 몰라도 복제된다 (가상 함수)
    }
    return result;
}

std::vector<Stage> createStoryStages()
{
    // 수치는 기획안 "스테이지 구성" 표의 값. 밸런싱 때 여기 값만 조정한다.
    // Stage는 unique_ptr 멤버 때문에 복사가 안 되므로 vector 안에서 바로 만든다(emplace_back)
    std::vector<Stage> stages;

    // 1일차: 튜토리얼, 일반 박스만. 5단 (기준 1분 30초)
    StageInfo day1;
    day1.day = 1;
    day1.name = "첫 출근";
    day1.dropIntervalMs = 800;
    day1.stickRate = 25;
    day1.mix = BoxMix{100, 0, 0, 0};
    day1.baseWage = 80000;
    day1.hasTutorial = true;
    stages.emplace_back(day1, std::make_unique<LineCountCondition>(5, 90000),
                        std::vector<std::unique_ptr<Gimmick>>());

    // 2일차: 파손주의·냉동 박스 등장 (냉동은 60초 뒤 녹음). 12단 (기준 3분)
    StageInfo day2;
    day2.day = 2;
    day2.name = "적응기";
    day2.dropIntervalMs = 600;
    day2.stickRate = 20;
    day2.mix = BoxMix{70, 15, 15, 0};
    day2.thawMs = 60000;
    day2.baseWage = 90000;
    stages.emplace_back(day2, std::make_unique<LineCountCondition>(12, 180000),
                        std::vector<std::unique_ptr<Gimmick>>());

    // 3일차: 중량 박스 등장 + 컨베이어 가속(30초) + 반장 순찰. 냉동 45초. 15단 (기준 3분 30초)
    StageInfo day3;
    day3.day = 3;
    day3.name = "추석 대목";
    day3.dropIntervalMs = 500;
    day3.stickRate = 15;
    day3.mix = BoxMix{55, 15, 15, 15};
    day3.thawMs = 45000;
    day3.baseWage = 110000;
    std::vector<std::unique_ptr<Gimmick>> day3Gimmicks;
    day3Gimmicks.push_back(std::make_unique<ConveyorRushGimmick>(30000));
    day3Gimmicks.push_back(std::make_unique<SupervisorGimmick>());
    stages.emplace_back(day3, std::make_unique<LineCountCondition>(15, 210000), std::move(day3Gimmicks));

    // 4일차: 3분 안에 10단 + 컨베이어 가속(45초). 냉동 30초
    StageInfo day4;
    day4.day = 4;
    day4.name = "마지막 트럭";
    day4.dropIntervalMs = 400;
    day4.stickRate = 15;
    day4.mix = BoxMix{55, 15, 15, 15};
    day4.thawMs = 30000;
    day4.baseWage = 130000;
    std::vector<std::unique_ptr<Gimmick>> day4Gimmicks;
    day4Gimmicks.push_back(std::make_unique<ConveyorRushGimmick>(45000));
    stages.emplace_back(day4, std::make_unique<TimeLimitCondition>(std::make_unique<LineCountCondition>(10), 180000),
                        std::move(day4Gimmicks));

    return stages;
}
