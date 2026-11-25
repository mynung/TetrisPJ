#pragma once
#include <vector>

#include "sound/SoundManager.h"
#include "stage/Stage.h"
#include "story/Ranking.h"
#include "story/WorkLog.h"

// 여러 장면이 함께 쓰는 게임 전체 데이터. Game이 하나만 만들어 들고, 장면에는 참조로 빌려준다.
// (원본은 이런 값들이 전부 전역변수였다 → 누가 언제 바꾸는지 추적하기 어려웠다)
//
// 장면보다 오래 살아야 하는 것들만 둔다:
//   stages  : 4일치 스테이지 규칙 (게임 시작 때 한 번 만들고 검사)
//   workLog : 날마다의 기록 (근무일 선택·플레이·정산이 같이 본다)
//   sound   : 효과음 (설정에서 켜고 끈다)
//   ranking : 일당 랭킹 (파일에 저장)
struct GameContext
{
    // 스테이지·대사 데이터가 잘못되면 여기서 예외 → 게임 화면을 띄우기 전에 원인을 알리고 끝낸다
    GameContext();

    // 날짜(1부터)의 스테이지. 없는 날짜면 std::out_of_range
    const Stage& stage(int day) const;
    int dayCount() const { return static_cast<int>(stages.size()); }

    // 근무한 날의 일당 합계 (기본급 + 수당). 정산서·랭킹에 쓴다
    long long totalWage() const;

    std::vector<Stage> stages;
    WorkLog workLog;
    SoundManager sound;
    Ranking ranking;
    int selectedDay = 1;       // 근무일 선택 화면에서 고른 날 (그날의 대사·플레이가 이 값을 쓴다)
    bool isDemoMode = false;   // 시연 모드: 모든 근무일 열림, 플레이 중 C 즉시 클리어 / F 즉시 실패
    int lastRank = -1;         // 방금 등록한 랭킹 순위(0부터). 랭킹 화면이 강조한다. 없으면 -1
};
