#pragma once
#include <memory>
#include <string>

#include "GameContext.h"
#include "input/InputHandler.h"
#include "render/Renderer.h"
#include "scene/Scene.h"

// 대화 장면이 어떤 대사인지
enum class StoryKind
{
    DayStart,
    DayClear,
    DayFail,
    Ending
};

// 만들 장면 정보 (장면 종류, 근무일, 대사 종류)
struct GameFlow
{
    SceneType type = SceneType::Title;
    int day = 1;                            // 근무일 (1부터)
    StoryKind story = StoryKind::DayStart;  // Story 장면에서만 쓴다
    bool isAfterWork = false;               // 엔딩 뒤 이름을 남기고 온 랭킹 화면인가
};

// 장면 전환과 메인 루프를 맡는다
class Game
{
public:
    explicit Game(const std::string& dataFolder);

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void play();   // 메인 루프

    // 콘솔 출력 인코딩을 맞춘다. main이 가장 먼저 부른다
    static void prepareConsole();

private:
    // 장면이 돌려준 결과로 다음 장면을 정한다
    void handleResult(SceneResult result);
    void afterTitle(SceneResult result);
    void afterDaySelect(SceneResult result);
    void afterStory(SceneResult result);
    void afterPlay(SceneResult result);
    void afterFailMenu(SceneResult result);
    void afterEnding(SceneResult result);
    void afterNameInput(SceneResult result);
    void afterRanking(SceneResult result);

    void startDay(int day);

    void changeScene(const GameFlow& next);

    // 엔딩 뒤 기록을 지우고 타이틀로
    void finishRun();

    // GameFlow로 실제 장면 객체를 만든다
    std::unique_ptr<Scene> createScene(const GameFlow& flow);

    // 선언 순서대로 만들어지므로 m_context(데이터 검사)가 m_renderer(콘솔 설정)보다 먼저 와야 한다
    GameContext m_context;
    std::unique_ptr<Renderer> m_renderer;
    InputHandler m_input;

    std::unique_ptr<Scene> m_currentScene;
    GameFlow m_currentFlow;
    bool m_isRunning = true;
    bool m_isReplay = false;   // 이미 완료한 날을 다시 하는 중인가
    bool m_hasShownFailStory = false;   // 실패 대사를 이미 봤나

    static constexpr int kFrameIntervalMs = 15;
};
