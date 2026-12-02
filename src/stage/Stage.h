#pragma once
#include <memory>
#include <string>
#include <vector>

#include "ClearCondition.h"
#include "../common/GameTypes.h"
#include "../box/BoxFactory.h"
#include "../gimmick/Gimmick.h"

// 근무일 하나의 고정 수치
struct StageInfo
{
    int day = 1;                  // 1~4일차
    std::string name;             // "첫 출근"
    int dropIntervalMs = 800;     // 시작 낙하 간격
    int stickRate = 20;           // 막대 모양 확률(%)
    int baseWage = 0;             // 클리어 기본급(원). 실패만 했으면 절반
    bool hasTutorial = false;     // 1일차 튜토리얼 팁
    Color wallColor = Color::DarkBlue;   // 벽, 바닥 색 (그날 나오는 칸 색과 겹치지 않게)
};

// 근무일 하루의 규칙: 박스 견본, 목표(ClearCondition), 기믹 견본. 진행 상황은 PlayScene이 든다
class Stage
{
public:
    // 수치가 잘못되면 std::invalid_argument (게임 시작 때 드러난다)
    Stage(StageInfo info, std::vector<BoxChance> boxes, std::unique_ptr<ClearCondition> clearCondition,
          std::vector<std::unique_ptr<Gimmick>> gimmicks);

    const std::string& name() const { return m_info.name; }
    std::string title() const;
    int dropIntervalMs() const { return m_info.dropIntervalMs; }
    int baseWage() const { return m_info.baseWage; }
    bool hasTutorial() const { return m_info.hasTutorial; }
    Color wallColor() const { return m_info.wallColor; }

    const BoxFactory& boxFactory() const { return m_factory; }

    const ClearCondition& clearCondition() const { return *m_clearCondition; }

    // 기믹을 처음 상태로 새로 만든다 (판마다)
    std::vector<std::unique_ptr<Gimmick>> createGimmicks() const;

    // 기믹 견본 목록 (설명 화면용)
    const std::vector<std::unique_ptr<Gimmick>>& gimmicks() const { return m_gimmicks; }

private:
    StageInfo m_info;
    BoxFactory m_factory;
    std::unique_ptr<ClearCondition> m_clearCondition;
    std::vector<std::unique_ptr<Gimmick>> m_gimmicks;
};

// 스토리 4일의 근무일 데이터
std::vector<Stage> createStoryStages();
