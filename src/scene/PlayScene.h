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

// 한 판이 지금 무엇을 하고 있는가. 플레이 중이 아니면 박스가 떨어지지 않고 게임 시간도 흐르지 않는다.
enum class PlayPhase
{
    Briefing,        // 근무 시작 전 안내 페이지 (Enter로 시작)
    Playing,         // 플레이 중
    Paused,          // P 일시정지: 같은 안내 페이지를 다시 보여 준다 (게임판을 가린다)
    Menu,            // Esc 일시정지 메뉴
    Breaking,        // 파손주의 박스가 깨지는 깜빡임 (0.3초)
    ClearingLines,   // 줄 삭제 연출 (0.25초)
    Finishing,       // 클리어·실패 연출 (0.5초)
    Result           // 결과 창, Enter를 기다림
};

// 상하차(테트리스) 한 판 = 근무일 하루.
// 원본 main()의 안쪽 for 루프(입력 → 낙하 → 줄 삭제 → 게임오버 판정)가 여기로 왔다.
//
// PlayScene은 "언제 누구에게 무엇을 시킬지"만 조율한다.
//   충돌·줄 삭제·해동 → Board,  박스 종류별 규칙 → Box,  수당 → PayKeeper,
//   목표 → Stage의 ClearCondition,  방해 요소 → Gimmick,  알림 → NoticeBoard,  팁 → TutorialGuide,
//   근무 안내 페이지 → StageBriefing
// 구현은 진행(PlayScene.cpp)과 그리기(PlaySceneDraw.cpp) 두 파일로 나눴다.
//
// Scene과 GimmickHost를 둘 다 상속한다 (부모 클래스가 둘인 다중 상속).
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
    // ---- 연출 시간 (ms). 진행과 그리기 두 파일이 같이 쓴다 ----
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
    void handleOtherKey(const InputHandler& input);   // 숫자 키(시연 모드)와 한글 입력 상태 안내
    void useDemoKey(int index);                       // 시연 키: 0부터 박스 종류 수까지는 다음 박스, 그다음은 기믹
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
    std::string demoKeyGuide() const;                       // "1 일반  2 파손주의 …" (useDemoKey와 같은 순서)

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
    int m_briefingMs = 0;       // 근무 안내가 떠 있던 시간 (처음 잠깐은 키를 버린다)
    int m_clearedLines = 0;
    int m_lastWarnedSecond = -1;

    PlayPhase m_phase = PlayPhase::Briefing;
    PlayPhase m_menuReturnPhase = PlayPhase::Playing;   // 메뉴에서 "계속하기"를 고르면 돌아갈 곳
    MenuCursor m_menu;
    std::vector<int> m_clearingRows;            // 삭제 연출 중인 줄 번호
    std::string m_breakingGlyph;                // 깨지는 연출 중에 보여 줄, 깨지기 전 글자

    bool m_isCleared = false;               // Finishing·Result: 클리어인가 실패인가
    int m_awardedBonus = 0;                 // 클리어할 때 받은 조기 완료 수당 (HUD·결과 창에 따로 보여 준다)
    bool m_isNewRecord = false;             // 이번 판이 그날 최고 기록을 바꿨나 (결과 창에 표시)
    std::string m_resultTitle;              // "3일차 근무 완료!" / "적재 실패" / "시간 초과" / "파손 클레임"
    std::vector<std::string> m_resultLines;

    bool m_isImeWarning = false;   // 한글 입력 상태로 눌린 키가 있었다 → 조작 안내 줄에 한/영 안내
    std::string m_demoKeys;        // 시연 키 안내 (판을 만들 때 한 번 만든다)
};
