#pragma once
#include <memory>

#include "GameContext.h"
#include "input/InputHandler.h"
#include "render/Renderer.h"
#include "scene/Scene.h"

// 대화 장면이 어떤 대사인지
enum class StoryKind
{
    DayStart,   // 근무 시작 전
    DayClear,   // 근무 완료 뒤
    DayFail,    // 실패 뒤
    Ending      // 엔딩 (어느 엔딩인지는 근무 기록으로 정해진다)
};

// 만들 장면 하나의 정보: 어떤 종류의 장면을, 며칠째 근무일로, (대화라면) 어떤 대사로 만들지.
// 예) { SceneType::Play, 3 } → 3일차 플레이,  { SceneType::Story, 2, StoryKind::DayFail } → 2일차 실패 대사
struct GameFlow
{
    SceneType type = SceneType::Title;
    int day = 1;                          // 근무일 (1부터). 날짜가 필요 없는 장면은 무시한다
    StoryKind story = StoryKind::DayStart;  // Story 장면에서만 쓴다
    bool isAfterWork = false;             // Ranking: 엔딩 뒤 이름을 남기고 온 것인가 (끝나면 새 게임)
};

// 프로그램 전체 흐름 관리자.
// "지금 어떤 장면인지" 들고 있고, 그 장면을 매 프레임 돌리며, 장면 전환을 처리한다.
// 테트리스 규칙(Board, Box, 점수)은 전혀 모른다 → 그건 PlayScene의 몫.
class Game
{
public:
    // 스테이지 데이터 검사 → 콘솔 준비 → 타이틀 장면. 실패하면 예외 (main이 받아서 알리고 종료)
    Game();

    // Game은 프로그램에 하나만 있고, 복사되면 장면·출력 장치가 둘로 갈라지므로 복사를 막는다.
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void play();   // 메인 루프. Quit 결과를 받을 때까지 반복

private:
    // 장면이 알려 준 결과를 보고 다음에 할 일을 정한다.
    // 장면 전환 분기는 전부 이 함수 한 곳에 모여 있다.
    void handleResult(SceneResult result);

    // 지금 장면을 next로 교체한다.
    void changeScene(const GameFlow& next);

    // 엔딩까지 본 한 판이 끝남: 근무 기록을 지우고 타이틀로 (다음 게임은 1일차부터)
    void finishRun();

    // GameFlow → 실제 장면 객체. 구체 장면 클래스(TitleScene, PlayScene...)를 아는 유일한 곳.
    std::unique_ptr<Scene> createScene(const GameFlow& flow);

    // 멤버는 선언 순서대로 만들어진다: 데이터(m_context)를 먼저 검사하고 나서 콘솔(m_renderer)을 바꾼다.
    // 그래서 데이터가 잘못되면 콘솔 설정을 건드리기 전에 끝난다.
    GameContext m_context;
    std::unique_ptr<Renderer> m_renderer;   // 추상 Renderer로 들고, 생성할 때 플랫폼별 렌더러를 넣는다
    InputHandler m_input;

    std::unique_ptr<Scene> m_currentScene;
    GameFlow m_currentFlow;   // 지금 장면이 무엇인지 기억한다 (handleResult가 분기할 때 기준)
    bool m_isRunning = true;

    // 한 프레임 간격 (원본 Sleep(15)). 매직 넘버 대신 이름 있는 상수로.
    static const int kFrameIntervalMs = 15;
};
