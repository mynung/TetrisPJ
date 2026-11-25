#include "Stage.h"

#include <stdexcept>

#include "LineCountCondition.h"
#include "TimeLimitCondition.h"
#include "../gimmick/ConveyorRushGimmick.h"
#include "../gimmick/SupervisorGimmick.h"

Stage::Stage(StageInfo info, std::unique_ptr<ClearCondition> clearCondition, std::vector<std::unique_ptr<Gimmick>> gimmicks)
    : m_info(info)
    , m_factory(info.stickRate, info.mix)   // 확률·비율 검사는 BoxFactory가 한다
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
    // 수치는 기획안 "스테이지 구성" 표의 초깃값. 4주차 밸런싱 때 여기 값만 조정한다.
    // StageInfo 순서: 날짜, 이름, 낙하 간격(ms), 막대 확률(%), {일반, 파손, 냉동} 비율, 기본 일당, 튜토리얼
    std::vector<Stage> stages;

    // Stage는 unique_ptr 멤버 때문에 복사가 안 되므로 vector 안에서 바로 만든다(emplace_back)
    // 1일차: 기믹 없음, 튜토리얼
    stages.emplace_back(StageInfo{1, "첫 출근", 800, 25, BoxMix{100, 0, 0}, 80000, true},
                        std::make_unique<LineCountCondition>(5),
                        std::vector<std::unique_ptr<Gimmick>>());

    // 2일차: 파손주의·냉동 박스 등장
    stages.emplace_back(StageInfo{2, "적응기", 600, 20, BoxMix{70, 15, 15}, 90000, false},
                        std::make_unique<LineCountCondition>(12),
                        std::vector<std::unique_ptr<Gimmick>>());

    // 3일차: 컨베이어 가속(30초) + 반장 순찰
    std::vector<std::unique_ptr<Gimmick>> day3;
    day3.push_back(std::make_unique<ConveyorRushGimmick>(30000));
    day3.push_back(std::make_unique<SupervisorGimmick>());
    stages.emplace_back(StageInfo{3, "추석 대목", 500, 15, BoxMix{60, 20, 20}, 110000, false},
                        std::make_unique<LineCountCondition>(15),
                        std::move(day3));

    // 4일차: 180초 안에 10단 + 컨베이어 가속(45초)
    std::vector<std::unique_ptr<Gimmick>> day4;
    day4.push_back(std::make_unique<ConveyorRushGimmick>(45000));
    stages.emplace_back(StageInfo{4, "마지막 트럭", 400, 15, BoxMix{60, 20, 20}, 130000, false},
                        std::make_unique<TimeLimitCondition>(std::make_unique<LineCountCondition>(10), 180000),
                        std::move(day4));

    return stages;
}
