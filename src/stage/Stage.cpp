#include "Stage.h"

#include <stdexcept>
#include <utility>

#include "LineCountCondition.h"
#include "TimeLimitCondition.h"
#include "../gimmick/ConveyorRushGimmick.h"
#include "../gimmick/SupervisorGimmick.h"

Stage::Stage(StageInfo info, std::unique_ptr<ClearCondition> clearCondition, std::vector<GimmickMaker> gimmicks)
    : m_info(std::move(info))
    , m_factory(m_info.stickRate, m_info.mix)   // 확률·비율 검사는 BoxFactory가 한다
    , m_clearCondition(std::move(clearCondition))
    , m_gimmickMakers(std::move(gimmicks))
{
    if (m_info.day < 1)
    {
        throw std::invalid_argument("Stage: 근무일 번호는 1 이상");
    }
    if (m_info.name.empty())
    {
        throw std::invalid_argument("Stage: 근무일 이름이 비어 있다");
    }
    if (m_info.dropInterval.count() <= 0)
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
    for (const GimmickMaker& make : m_gimmickMakers)
    {
        if (!make)
        {
            throw std::invalid_argument("Stage: 비어 있는 기믹 생성 함수");
        }
    }
}

std::string Stage::title() const
{
    return std::to_string(m_info.day) + "일차 · " + m_info.name;
}

std::vector<std::unique_ptr<Gimmick>> Stage::createGimmicks() const
{
    std::vector<std::unique_ptr<Gimmick>> gimmicks;
    for (const GimmickMaker& make : m_gimmickMakers)
    {
        gimmicks.push_back(make());
    }
    return gimmicks;
}

namespace
{
    using std::chrono::milliseconds;
    using std::chrono::seconds;

    GimmickMaker conveyorRush(seconds period)
    {
        return [period] { return std::make_unique<ConveyorRushGimmick>(period); };
    }

    GimmickMaker supervisor()
    {
        return [] { return std::make_unique<SupervisorGimmick>(); };
    }

    std::unique_ptr<ClearCondition> lines(int target)
    {
        return std::make_unique<LineCountCondition>(target);
    }

    std::unique_ptr<ClearCondition> withinTime(seconds limit, std::unique_ptr<ClearCondition> inner)
    {
        return std::make_unique<TimeLimitCondition>(std::move(inner), limit);
    }
}

std::vector<Stage> createStoryStages()
{
    // 수치는 기획안 "스테이지 구성" 표의 초깃값. 4주차 밸런싱 때 여기 값만 조정한다.
    std::vector<Stage> stages;
    stages.reserve(4);

    // Stage는 unique_ptr 멤버 때문에 복사가 안 되므로 vector 안에서 바로 만든다(emplace_back)
    stages.emplace_back(
        StageInfo{1, "첫 출근", milliseconds{800}, 25, BoxMix{100, 0, 0}, 80000, true},
        lines(5),
        std::vector<GimmickMaker>{});

    stages.emplace_back(
        StageInfo{2, "적응기", milliseconds{600}, 20, BoxMix{70, 15, 15}, 90000, false},
        lines(12),
        std::vector<GimmickMaker>{});

    stages.emplace_back(
        StageInfo{3, "추석 대목", milliseconds{500}, 15, BoxMix{60, 20, 20}, 110000, false},
        lines(15),
        std::vector<GimmickMaker>{conveyorRush(seconds{30}), supervisor()});

    stages.emplace_back(
        StageInfo{4, "마지막 트럭", milliseconds{400}, 15, BoxMix{60, 20, 20}, 130000, false},
        withinTime(seconds{180}, lines(10)),
        std::vector<GimmickMaker>{conveyorRush(seconds{45})});

    return stages;
}
