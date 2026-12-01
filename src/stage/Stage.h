#pragma once
#include <memory>
#include <string>
#include <vector>

#include "ClearCondition.h"
#include "../box/BoxFactory.h"
#include "../gimmick/Gimmick.h"

// 스테이지(근무일) 하나의 고정 수치. 플레이 중에 바뀌지 않는다.
struct StageInfo
{
    int day = 1;                  // 1~4일차
    std::string name;             // "첫 출근"
    int dropIntervalMs = 800;     // 시작 낙하 간격 (한 칸 내려오는 데 걸리는 시간)
    int stickRate = 20;           // 막대 모양 확률(%)
    BoxMix mix;                   // 박스 종류 비율
    int thawMs = 0;               // 냉동 박스가 고정된 뒤 녹을 때까지 (0이면 녹지 않음)
    int baseWage = 0;             // 클리어 기본급(원). 실패만 했으면 절반
    bool hasTutorial = false;     // 1일차 튜토리얼 팁
};

// 스테이지 하나 = 근무일 하루. 원본 struct STAGE { speed, stick_rate, clear_line }에 해당한다.
// 원본과 달리 클리어 조건을 숫자가 아니라 ClearCondition 객체로, 기믹을 목록으로 들고 있어서
// 스테이지마다 다른 종류의 목표·방해 요소를 데이터 조합만으로 줄 수 있다.
//
// 진행 상황(지운 줄 수, 경과 시간, 점수)은 여기 두지 않고 PlayScene이 들고 있다.
// Stage는 "규칙"만 담는다 → 모든 멤버 함수가 const.
class Stage
{
public:
    // 수치가 잘못되면(낙하 간격 0 이하, 조건 없음, 확률·비율·시간 범위 밖 등) std::invalid_argument.
    // 게임 시작 때 모든 스테이지를 만들어 두므로, 데이터 실수는 플레이 도중이 아니라 시작할 때 드러난다.
    // gimmicks: 기믹 견본들. 판을 시작할 때마다 clone()으로 새로 만들어 쓴다.
    Stage(StageInfo info, std::unique_ptr<ClearCondition> clearCondition, std::vector<std::unique_ptr<Gimmick>> gimmicks);

    int day() const { return m_info.day; }
    const std::string& name() const { return m_info.name; }
    std::string title() const;                      // "1일차 · 첫 출근"
    int dropIntervalMs() const { return m_info.dropIntervalMs; }
    int baseWage() const { return m_info.baseWage; }
    bool hasTutorial() const { return m_info.hasTutorial; }

    const BoxFactory& boxFactory() const { return m_factory; }

    // 참조로 돌려준다: Stage가 계속 소유하고, 쓰는 쪽은 빌려 보기만 한다.
    const ClearCondition& clearCondition() const { return *m_clearCondition; }

    // 이 스테이지의 기믹을 처음 상태로 새로 만든다 (판을 시작할 때마다 부른다)
    std::vector<std::unique_ptr<Gimmick>> createGimmicks() const;

    // 기믹 견본 목록 (설명 화면이 이름·규칙을 읽어 보여준다. 직접 돌리지는 않는다)
    const std::vector<std::unique_ptr<Gimmick>>& gimmicks() const { return m_gimmicks; }

private:
    StageInfo m_info;
    BoxFactory m_factory;
    std::unique_ptr<ClearCondition> m_clearCondition;   // 조건은 스테이지마다 하나, 주인도 하나 → unique_ptr
    std::vector<std::unique_ptr<Gimmick>> m_gimmicks;    // 기믹 견본 (직접 돌리지 않고 복제해서 쓴다)
};

// 기획안의 스토리 4일(1일차 첫 출근 ~ 4일차 마지막 트럭).
// 스테이지 수치는 이 함수 한곳에만 있다 → 밸런싱 때 코드 로직은 고치지 않고 값만 바꾼다.
std::vector<Stage> createStoryStages();
