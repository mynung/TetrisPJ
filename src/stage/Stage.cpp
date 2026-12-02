#include "Stage.h"

#include <stdexcept>

#include "BreakLimitCondition.h"
#include "LineCountCondition.h"
#include "TimeLimitCondition.h"
#include "../box/FragileBox.h"
#include "../box/FrozenBox.h"
#include "../box/HeavyBox.h"
#include "../box/NormalBox.h"
#include "../gimmick/ConveyorRushGimmick.h"
#include "../gimmick/SupervisorGimmick.h"

Stage::Stage(StageInfo info, std::vector<BoxChance> boxes, std::unique_ptr<ClearCondition> clearCondition,
             std::vector<std::unique_ptr<Gimmick>> gimmicks)
    : m_info(info)
    , m_factory(info.stickRate, std::move(boxes))
    , m_clearCondition(std::move(clearCondition))
    , m_gimmicks(std::move(gimmicks))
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
    if (m_info.wallColor == Color::Black)
    {
        throw std::invalid_argument("Stage: 벽 색이 검정이면 벽이 보이지 않는다");
    }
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
        result.push_back(prototype->clone());
    }
    return result;
}

std::vector<Stage> createStoryStages()
{
    // 근무일 데이터. 밸런싱 때 여기 값만 바꾼다 (박스 견본의 모양은 쓰지 않아서 모두 T)
    // 벽 색은 그날 나오는 박스, 깨진 칸 색과 겹치지 않게 고른다 (시험이 검사한다)
    std::vector<Stage> stages;

    // 1일차: 튜토리얼, 일반 박스만. 5단 (기준 1분 30초)
    StageInfo day1;
    day1.day = 1;
    day1.name = "첫 출근";
    day1.dropIntervalMs = 800;
    day1.stickRate = 25;
    day1.baseWage = 80000;
    day1.hasTutorial = true;
    day1.wallColor = Color::DarkGray;
    std::vector<BoxChance> day1Boxes;
    day1Boxes.push_back(BoxChance{std::make_unique<NormalBox>(ShapeType::T), 100});
    stages.emplace_back(day1, std::move(day1Boxes), std::make_unique<LineCountCondition>(5, 90000),
                        std::vector<std::unique_ptr<Gimmick>>());

    // 2일차: 파손주의, 냉동 박스 등장 (냉동은 60초 뒤 녹음). 12단 (기준 3분)
    StageInfo day2;
    day2.day = 2;
    day2.name = "적응기";
    day2.dropIntervalMs = 600;
    day2.stickRate = 20;
    day2.baseWage = 90000;
    day2.wallColor = Color::DarkYellow;
    std::vector<BoxChance> day2Boxes;
    day2Boxes.push_back(BoxChance{std::make_unique<NormalBox>(ShapeType::T), 70});
    day2Boxes.push_back(BoxChance{std::make_unique<FragileBox>(ShapeType::T), 15});
    day2Boxes.push_back(BoxChance{std::make_unique<FrozenBox>(ShapeType::T, 60000), 15});
    stages.emplace_back(day2, std::move(day2Boxes), std::make_unique<LineCountCondition>(12, 180000),
                        std::vector<std::unique_ptr<Gimmick>>());

    // 3일차: 중량 박스 + 컨베이어 가속 + 반장 순찰. 12단, 파손 5회를 넘기면 클레임
    StageInfo day3;
    day3.day = 3;
    day3.name = "추석 대목";
    day3.dropIntervalMs = 500;
    day3.stickRate = 15;
    day3.baseWage = 110000;
    day3.wallColor = Color::DarkBlue;
    std::vector<BoxChance> day3Boxes;
    day3Boxes.push_back(BoxChance{std::make_unique<NormalBox>(ShapeType::T), 55});
    day3Boxes.push_back(BoxChance{std::make_unique<FragileBox>(ShapeType::T), 15});
    day3Boxes.push_back(BoxChance{std::make_unique<FrozenBox>(ShapeType::T, 45000), 15});
    day3Boxes.push_back(BoxChance{std::make_unique<HeavyBox>(ShapeType::T), 15});
    std::vector<std::unique_ptr<Gimmick>> day3Gimmicks;
    day3Gimmicks.push_back(std::make_unique<ConveyorRushGimmick>(30000));
    day3Gimmicks.push_back(std::make_unique<SupervisorGimmick>());
    stages.emplace_back(day3, std::move(day3Boxes),
                        std::make_unique<BreakLimitCondition>(std::make_unique<LineCountCondition>(12, 210000), 5),
                        std::move(day3Gimmicks));

    // 4일차: 3분 안에 10단 + 컨베이어 가속(20초) + 파손 3회 한도. 냉동 30초
    StageInfo day4;
    day4.day = 4;
    day4.name = "마지막 트럭";
    day4.dropIntervalMs = 400;
    day4.stickRate = 15;
    day4.baseWage = 130000;
    day4.wallColor = Color::DarkBlue;
    std::vector<BoxChance> day4Boxes;
    day4Boxes.push_back(BoxChance{std::make_unique<NormalBox>(ShapeType::T), 55});
    day4Boxes.push_back(BoxChance{std::make_unique<FragileBox>(ShapeType::T), 15});
    day4Boxes.push_back(BoxChance{std::make_unique<FrozenBox>(ShapeType::T, 30000), 15});
    day4Boxes.push_back(BoxChance{std::make_unique<HeavyBox>(ShapeType::T), 15});
    std::vector<std::unique_ptr<Gimmick>> day4Gimmicks;
    day4Gimmicks.push_back(std::make_unique<ConveyorRushGimmick>(20000));
    stages.emplace_back(day4, std::move(day4Boxes),
                        std::make_unique<BreakLimitCondition>(
                            std::make_unique<TimeLimitCondition>(std::make_unique<LineCountCondition>(10), 180000), 3),
                        std::move(day4Gimmicks));

    return stages;
}
