#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Scene.h"
#include "../GameContext.h"
#include "../board/Board.h"
#include "../box/Box.h"
#include "../common/FrameTimer.h"
#include "../gimmick/Gimmick.h"
#include "../play/NoticeBoard.h"
#include "../play/PayKeeper.h"
#include "../play/StageBriefing.h"
#include "../play/TutorialGuide.h"

// 상하차(테트리스) 한 판 = 근무일 하루.
// 원본 main()의 안쪽 for 루프(입력 → 낙하 → 줄 삭제 → 게임오버 판정)가 여기로 왔다.
//
// PlayScene은 "언제 누구에게 무엇을 시킬지"만 조율한다.
//   충돌·줄 삭제·해동 → Board,  박스 종류별 규칙 → Box,  수당 → PayKeeper,
//   목표 → Stage의 ClearCondition,  방해 요소 → Gimmick,  알림 → NoticeBoard,  팁 → TutorialGuide,
//   근무 설명 페이지 → StageBriefing
//
// Scene과 GimmickHost를 둘 다 상속한다 (다중 상속).
// Scene으로서는 Game이 돌리고, GimmickHost로서는 기믹에게 알림·소리·낙하 간격 창구를 열어 준다.
class PlayScene : public Scene, public GimmickHost
{
public:
    // day: 1부터. 없는 날짜면 std::out_of_range
    PlayScene(GameContext& context, int day);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

    // ---- GimmickHost: 기믹이 쓰는 창구 ----
    void notify(const std::string& text, Color color) override;
    void playSound(Sfx sfx) override;
    int dropIntervalMs() const override;
    void setDropIntervalMs(int intervalMs) override;

private:
    // 지금 무엇을 하고 있는가. 플레이 중이 아니면 박스가 떨어지지 않고 게임 시간도 흐르지 않는다.
    enum class Phase
    {
        Briefing,        // 근무 시작 전 설명 페이지 (Enter로 시작)
        Playing,         // 플레이 중
        Paused,          // P 일시정지: 같은 설명 페이지를 다시 보여준다 (게임판을 가린다)
        Menu,            // Esc 일시정지 메뉴
        Breaking,        // 파손주의 박스가 깨지는 깜빡임 (0.3초)
        ClearingLines,   // 줄 삭제 연출 (0.25초)
        Finishing,       // 클리어·실패 연출 (0.5초)
        Result           // 결과 창, Enter를 기다림
    };

    // ---- 진행 ----
    SceneResult updateBriefing(InputHandler& input);
    SceneResult updatePlaying(InputHandler& input, int dtMs);
    SceneResult updatePaused(InputHandler& input);
    SceneResult updateMenu(InputHandler& input);
    SceneResult updateResult(InputHandler& input);
    void advanceEffect(int dtMs);
    void openMenu();

    void handleCommand(Command command);
    bool tryShift(Point delta);   // 막히면 움직이지 않고 false (원본: 이동 → strike_check → 되돌리기)
    void tryRotate();             // 회전 + 벽·박스에 걸리면 옆으로 밀어서 다시 시도 (회전 보정)
    void softDrop();
    void hardDrop();

    // 바닥 도착: 게임판에 고정 → (중량 충격) → 줄이 찼으면 삭제 연출 시작
    void lockCurrent(LandingEvent event);
    void finishLineClear();    // 연출이 끝난 줄을 실제로 지우고 수당 계산
    void afterLock();          // 목표 확인 → 다음 박스
    void spawnNext();
    void checkConditions();
    void startClear();
    void startFail(const std::string& reason);
    void applyDamage(const std::string& what);   // 파손·해동·중량 충격: 감점 + 파손 횟수 + 알림 + 소리
    void warnTimeLeft();       // 남은 시간 10초 이하면 매초 경고음

    StageProgress progress() const;
    int payMultiplier() const;
    std::vector<std::string> resultRows(int bonus) const;   // 결과 창의 표

    // ---- 그리기 ----
    void drawWalls(Renderer& renderer) const;
    void drawStack(Renderer& renderer) const;
    void drawFalling(Renderer& renderer) const;
    void drawLineClearEffect(Renderer& renderer) const;
    void drawFinishEffect(Renderer& renderer) const;
    void drawMenu(Renderer& renderer) const;
    void drawResult(Renderer& renderer) const;
    void drawNext(Renderer& renderer) const;
    void drawHud(Renderer& renderer) const;
    void drawNotices(Renderer& renderer) const;
    void drawControls(Renderer& renderer) const;
    void drawBoardCentered(Renderer& renderer, int y, const std::string& text, Color color) const;   // 게임판 가운데 정렬
    Color stackColor(const Cell& cell) const;   // 쌓인 칸의 색 (곧 녹을 냉동 칸은 깜빡인다)

    GameContext& m_context;
    const Stage& m_stage;
    int m_day;

    Board m_board;
    PayKeeper m_pay;
    NoticeBoard m_notices;
    TutorialGuide m_tutorial;
    StageBriefing m_briefing;
    std::vector<std::unique_ptr<Gimmick>> m_gimmicks;

    std::unique_ptr<Box> m_current;   // 떨어지는 박스 (원본 block_shape + block_angle)
    std::unique_ptr<Box> m_next;      // 다음 박스 (원본 next_block_shape)
    Point m_position;                 // m_current의 4×4 틀 왼쪽 위 (원본 block_x, block_y)

    FrameTimer m_timer;
    int m_dropIntervalMs;       // 지금 낙하 간격 (컨베이어 가속이 줄인다)
    int m_dropTimerMs = 0;      // 마지막 낙하 이후 지난 시간
    int m_playTimeMs = 0;       // 실제 플레이한 시간 (일시정지·연출 제외)
    int m_effectTimeMs = 0;     // 지금 연출이 시작된 뒤 지난 시간
    int m_clearedLines = 0;
    int m_lastWarnedSecond = -1;

    Phase m_phase = Phase::Briefing;
    Phase m_menuReturnPhase = Phase::Playing;   // 메뉴에서 "계속하기"를 고르면 돌아갈 곳
    std::vector<int> m_clearingRows;            // 삭제 연출 중인 줄 번호
    int m_menuIndex = 0;

    bool m_isCleared = false;               // Finishing·Result: 클리어인가 실패인가
    int m_awardedBonus = 0;                 // 클리어할 때 받은 조기 완료 수당 (HUD·결과 창에 따로 보여준다)
    std::string m_resultTitle;              // "3일차 근무 완료!" / "적재 실패" / "시간 초과"
    std::vector<std::string> m_resultLines;
};
