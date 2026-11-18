#pragma once
#include <random>
#include <vector>

#include "sound/SoundManager.h"
#include "stage/Stage.h"
#include "story/WorkLog.h"

// 여러 장면이 함께 쓰는 게임 전체 데이터. Game이 하나만 만들어 들고, 장면에는 참조로 빌려준다.
// (원본은 이런 값들이 전부 전역변수였다 → 누가 언제 바꾸는지 추적하기 어려웠다)
//
// 장면보다 오래 살아야 하는 것들만 둔다:
//   stages  : 4일치 스테이지 규칙 (게임 시작 때 한 번 만들고 검사)
//   workLog : 날마다의 기록 (근무일 선택·플레이·정산이 같이 본다)
//   sound   : 효과음
//   rng     : 난수 (박스 뽑기, 반장 순찰 간격, 타이틀 장식). 하나를 같이 써서 매번 새로 만들지 않는다
struct GameContext
{
    // 스테이지·대사 데이터가 잘못되면 여기서 예외 → 게임 화면을 띄우기 전에 원인을 알리고 끝낸다
    GameContext();

    // 날짜(1부터)의 스테이지. 없는 날짜면 std::out_of_range
    const Stage& stage(int day) const;
    int dayCount() const { return static_cast<int>(stages.size()); }

    std::vector<Stage> stages;
    WorkLog workLog;
    SoundManager sound;
    std::mt19937 rng;
    int selectedDay = 1;   // 근무일 선택 화면에서 고른 날 (그날의 대사·플레이가 이 값을 쓴다)
};
