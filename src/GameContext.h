#pragma once
#include <string>
#include <vector>

#include "sound/SoundManager.h"
#include "stage/Stage.h"
#include "story/Ranking.h"
#include "story/WorkLog.h"

// 여러 장면이 같이 쓰는 게임 데이터. Game이 하나 들고 장면에는 참조로 넘긴다
class GameContext
{
public:
    // dataFolder: 효과음, 랭킹 파일이 있는 폴더
    explicit GameContext(const std::string& dataFolder = "");

    // argv[0]로 효과음, 랭킹 파일이 있는 폴더를 찾는다. 못 찾으면 ""
    static std::string findDataFolder(const std::string& programPath);

    const Stage& stage(int day) const;
    int dayCount() const { return static_cast<int>(m_stages.size()); }

    WorkLog& workLog() { return m_workLog; }
    SoundManager& sound() { return m_sound; }
    Ranking& ranking() { return m_ranking; }

    // 근무일 선택에서 고른 날
    int selectedDay() const { return m_selectedDay; }
    void selectDay(int day);

    // 시연 모드: 모든 근무일이 열린다. 켜고 끌 때 근무 기록을 지운다
    bool isDemoMode() const { return m_isDemoMode; }
    void setDemoMode(bool isOn);

    // 방금 랭킹에 등록한 순위 (0부터, 없으면 -1)
    int lastRank() const { return m_lastRank; }
    void setLastRank(int rank) { m_lastRank = rank; }

    // 일당 합계 (기본급 + 수당)
    long long totalWage() const;

    // 랭킹에 이름을 남길 수 있나 (시연 판은 안 된다)
    bool canEnterRanking() const;

    // 새 게임: 근무 기록과 순위를 지운다
    void startNewRun();

private:
    std::vector<Stage> m_stages;
    WorkLog m_workLog;
    SoundManager m_sound;
    Ranking m_ranking;
    int m_selectedDay = 1;
    bool m_isDemoMode = false;
    int m_lastRank = -1;
};
