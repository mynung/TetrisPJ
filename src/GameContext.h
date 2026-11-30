#pragma once
#include <string>
#include <vector>

#include "sound/SoundManager.h"
#include "stage/Stage.h"
#include "story/Ranking.h"
#include "story/WorkLog.h"

// 여러 장면이 함께 쓰는 게임 전체 데이터. Game이 하나만 만들어 들고, 장면에는 참조로 빌려준다.
// (원본은 이런 값들이 전부 전역 변수였다 → 누가 언제 바꾸는지 추적하기 어려웠다)
//
// 멤버는 모두 private이고 장면은 아래 함수로만 읽고 바꾼다.
// 그래서 "시연 모드를 바꾸면 기록을 지운다"처럼 바꿀 때 같이 지켜야 하는 규칙을 이 클래스 한 곳에서 지킨다.
class GameContext
{
public:
    // dataFolder: 효과음(assets/sound/)과 랭킹 파일(ranking.txt)이 있는 폴더, 끝에 '/' 포함 ("" = 지금 작업 폴더).
    // 스테이지·대사 데이터가 잘못되면 여기서 예외 → 게임 화면을 띄우기 전에 원인을 알리고 끝낸다
    explicit GameContext(const std::string& dataFolder = "");

    // 실행 파일 경로(main의 argv[0])로 데이터 폴더를 찾는다: 작업 폴더 → 실행 파일 폴더 → 그 위 → 그 위의 위.
    // 그래서 VS에서 F5로 실행해도, x64\Debug의 exe를 더블클릭해도 같은 효과음·랭킹 파일을 쓴다. 못 찾으면 ""
    static std::string findDataFolder(const std::string& programPath);

    // 날짜(1부터)의 스테이지. 없는 날짜면 std::out_of_range
    const Stage& stage(int day) const;
    int dayCount() const { return static_cast<int>(m_stages.size()); }

    WorkLog& workLog() { return m_workLog; }   // 날마다의 기록 (근무일 선택·플레이·정산이 같이 본다)
    SoundManager& sound() { return m_sound; }
    Ranking& ranking() { return m_ranking; }

    // 근무일 선택 화면에서 고른 날 (그날의 대사·플레이가 이 값을 쓴다). 없는 날짜면 std::out_of_range
    int selectedDay() const { return m_selectedDay; }
    void selectDay(int day);

    // 시연 모드: 모든 근무일이 열리고, 플레이 중 C·F·숫자 키를 쓸 수 있다.
    // 켜거나 끄면 근무 기록을 처음으로 돌린다 (시연 판 기록과 진짜 기록을 섞지 않게)
    bool isDemoMode() const { return m_isDemoMode; }
    void setDemoMode(bool isOn);

    // 방금 랭킹에 등록한 순위(0부터). 랭킹 화면이 강조한다. 10위 밖이거나 없으면 -1
    int lastRank() const { return m_lastRank; }
    void setLastRank(int rank) { m_lastRank = rank; }

    // 근무한 날의 일당 합계 (기본급 + 수당). 정산서·랭킹에 쓴다
    long long totalWage() const;

    // 랭킹에 이름을 남길 수 있나: 일당을 받은 날이 있고, 시연 모드가 아닐 때 (시연 판은 진짜 기록과 섞지 않는다)
    bool canEnterRanking() const;

    // 엔딩을 본 뒤 새 게임: 근무 기록과 방금 순위를 지운다 (설정·랭킹은 그대로)
    void startNewRun();

private:
    std::vector<Stage> m_stages;   // 4일치 스테이지 규칙 (게임 시작 때 한 번 만들고 검사)
    WorkLog m_workLog;
    SoundManager m_sound;
    Ranking m_ranking;             // 일당 랭킹 (파일에 저장)
    int m_selectedDay = 1;
    bool m_isDemoMode = false;
    int m_lastRank = -1;
};
