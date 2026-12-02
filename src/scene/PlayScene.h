#pragma once
#include <array>
#include <memory>
#include <string>
#include <vector>

#include "MenuCursor.h"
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

// 한 판의 진행 상태 (Playing일 때만 박스가 떨어진다)
enum class PlayPhase
{
    Briefing,        // 근무 안내 (Enter로 시작)
    Playing,
    Paused,          // P 일시정지 (안내 페이지)
    Menu,            // Esc 일시정지 메뉴
    Breaking,        // 파손주의 박스가 깨지는 연출
    ClearingLines,   // 줄 삭제 연출
    Finishing,       // 클리어, 실패 연출
    Result           // 결과 창
};

// 상하차 한 판 = 근무일 하루. 규칙은 Board, Box, PayKeeper, ClearCondition, Gimmick에 맡기고 순서만 조율한다
// 기믹에게는 GimmickHost로 알림, 소리, 낙하 간격 창구를 열어 준다
class PlayScene : public Scene, public GimmickHost
{
public:
    PlayScene(GameContext& context, int day);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

    // ---- GimmickHost ----
    void notify(const std::string& text, Color color) override;
    void playSound(Sfx sfx) override;
    int dropIntervalMs() const override;
    void setDropIntervalMs(int intervalMs) override;

private:
    // ---- 연출 시간 (ms) ----
    static constexpr int kBreakFlashMs = 300;
    static constexpr int kBreakFlashStepMs = 75;
    static constexpr int kLineClearMs = 250;
    static constexpr int kFinishMs = 500;

    static constexpr std::array<const char*, 3> kMenuItems = {"계속하기", "처음부터", "근무일 선택"};   // [12주] Esc 메뉴

    // ---- 진행 (PlayScene.cpp) ----
    SceneResult updateBriefing(InputHandler& input, int dtMs);
    SceneResult updatePlaying(InputHandler& input, int dtMs);
    SceneResult updatePaused(InputHandler& input);
    SceneResult updateMenu(InputHandler& input);
    SceneResult updateResult(InputHandler& input);
    void advanceEffect(int dtMs);
    void openMenu();

    void handleCommand(Command command);
    void handleOtherKey(const InputHandler& input);   // 숫자 키(시연)와 한/영 안내
    void useDemoKey(int index);                       // 시연 키: 박스 종류 다음은 기믹
    bool tryShift(Point delta);   // 막히면 움직이지 않고 false
    void tryRotate();             // 회전 (막히면 옆으로 밀어 본다)
    void softDrop();
    void hardDrop();

    // 바닥 도착: 고정하고 줄이 찼으면 삭제 연출
    void lockCurrent(LandingEvent event);
    void finishLineClear();    // 줄을 지우고 수당 계산
    void afterLock();          // 목표 확인 → 다음 박스
    void spawnNext();
    void checkConditions();
    void startClear();
    void startFail(const std::string& reason);
    void applyDamage(const std::string& what);   // 파손 처리 (감점, 알림, 소리)
    void warnTimeLeft();

    StageProgress progress() const;
    int payMultiplier() const;
    std::vector<std::string> resultRows(int bonus) const;
    std::string demoKeyGuide() const;

    // ---- 그리기 (PlaySceneDraw.cpp) ----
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
    void drawDemoKeys(Renderer& renderer) const;
    Color stackColor(const Cell& cell) const;   // 곧 녹을 냉동 칸은 깜빡인다

    GameContext& m_context;
    const Stage& m_stage;
    int m_day;

    Board m_board;
    PayKeeper m_pay;
    NoticeBoard m_notices;
    TutorialGuide m_tutorial;
    StageBriefing m_briefing;
    std::vector<std::unique_ptr<Gimmick>> m_gimmicks;

    std::unique_ptr<Box> m_current;   // 떨어지는 박스
    std::unique_ptr<Box> m_next;      // 다음 박스
    Point m_position;                 // m_current의 4×4 틀 왼쪽 위

    FrameTimer m_timer;
    int m_dropIntervalMs;
    int m_dropTimerMs = 0;
    int m_playTimeMs = 0;       // 일시정지, 연출 제외
    int m_effectTimeMs = 0;
    int m_briefingMs = 0;
    int m_clearedLines = 0;
    int m_lastWarnedSecond = -1;

    PlayPhase m_phase = PlayPhase::Briefing;
    PlayPhase m_menuReturnPhase = PlayPhase::Playing;   // 메뉴에서 "계속하기"로 돌아갈 곳
    MenuCursor m_menu;
    std::vector<int> m_clearingRows;
    std::string m_breakingGlyph;

    bool m_isCleared = false;
    int m_awardedBonus = 0;                 // 조기 완료 수당
    bool m_isNewRecord = false;             // 그날 최고 기록을 바꿨나
    std::string m_resultTitle;
    std::vector<std::string> m_resultLines;

    bool m_isImeWarning = false;   // 한/영 안내를 띄울까
    std::string m_demoKeys;
};
