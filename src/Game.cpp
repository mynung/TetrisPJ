#include "Game.h"

#include <stdexcept>
#include <string>

#ifdef _WIN32
#include "render/ConsoleRenderer.h"
#else
#include "render/AnsiRenderer.h"
#endif
#include "scene/DaySelectScene.h"
#include "scene/EndingScene.h"
#include "scene/FailMenuScene.h"
#include "scene/HelpScene.h"
#include "scene/NameInputScene.h"
#include "scene/PlayScene.h"
#include "scene/RankingScene.h"
#include "scene/SettingsScene.h"
#include "scene/SettlementScene.h"
#include "scene/StoryScene.h"
#include "scene/TitleScene.h"
#include "common/Clock.h"
#include "story/Script.h"

// 실행 환경에 맞는 렌더러를 만든다. 구체 렌더러 클래스를 아는 유일한 곳.
// Windows: Windows 콘솔 API(ConsoleRenderer), macOS·Linux: ANSI 터미널(AnsiRenderer)
static std::unique_ptr<Renderer> createPlatformRenderer()
{
#ifdef _WIN32
    return std::make_unique<ConsoleRenderer>();
#else
    return std::make_unique<AnsiRenderer>();
#endif
}

// 대화 장면 정보 하나
static GameFlow storyFlow(int day, StoryKind kind)
{
    return GameFlow{SceneType::Story, day, kind};
}

// 근무일 대사의 종류 → 대사 데이터(Script)가 쓰는 때
static StoryMoment momentOf(StoryKind kind)
{
    switch (kind)
    {
    case StoryKind::DayClear:
        return StoryMoment::Clear;
    case StoryKind::DayFail:
        return StoryMoment::Fail;
    case StoryKind::DayStart:
    case StoryKind::Ending:
        break;
    }
    return StoryMoment::Start;
}

Game::Game(const std::string& dataFolder)
    : m_context(dataFolder)
    , m_renderer(createPlatformRenderer())   // 추상 타입으로 들고, 구체 타입은 createPlatformRenderer 한 곳에서만 정한다
{
    changeScene(GameFlow{SceneType::Title});   // 첫 장면도 일반 전환과 같은 경로로 시작 → onEnter가 빠짐없이 불림
}

void Game::prepareConsole()
{
#ifdef _WIN32
    ConsoleRenderer::prepareOutputEncoding();
#endif
}

void Game::play()
{
    while (m_isRunning)
    {
        // Game은 지금 장면이 Title인지 Play인지 모른다. Scene의 가상 함수로 부르면 장면마다 자기 update·render가 불린다
        const SceneResult result = m_currentScene->update(m_input);

        // 장면은 매 프레임 자기 화면 전체를 그린다. 실제 콘솔에는 바뀐 칸만 출력된다
        m_renderer->clear();
        m_currentScene->render(*m_renderer);
        m_renderer->present();

        // 전환은 update/render가 끝난 뒤에만 한다.
        // update 도중에 장면을 지우면 실행 중인 자기 자신(this)을 삭제하는 셈이 되기 때문.
        handleResult(result);

        Clock::sleepMs(kFrameIntervalMs);   // 원본 Sleep(15)
    }
}

void Game::handleResult(SceneResult result)
{
    if (result == SceneResult::Ongoing)
    {
        return;
    }
    if (result == SceneResult::Quit)
    {
        m_currentScene->onExit();
        m_isRunning = false;
        return;
    }

    // 장면 전환 표:
    //   타이틀 ─ 근무 시작 → 근무일 선택 → (처음 하는 날이면 시작 대사) → 플레이(근무 안내부터)
    //         ├ 게임 설명 / 일당 랭킹 / 설정 → 타이틀
    //   플레이 ─ 완료 → (처음 완료한 날이면 완료 대사) → 근무일 선택
    //         └ 실패 → (처음 하는 날의 첫 실패면 실패 대사) → 실패 메뉴 [다시 하기 / 근무일 선택 / 퇴근하기]
    //   근무일 선택·실패 메뉴의 퇴근하기 → 정산 → 엔딩 대사 → 엔딩 → 이름 입력 → 랭킹 → 타이틀(새 게임)
    switch (m_currentFlow.type)
    {
    case SceneType::Title:
        afterTitle(result);
        break;
    case SceneType::Help:
    case SceneType::Settings:
        if (result == SceneResult::Back || result == SceneResult::Finished)
        {
            changeScene(GameFlow{SceneType::Title});
        }
        break;
    case SceneType::Ranking:
        afterRanking(result);
        break;
    case SceneType::NameInput:
        afterNameInput(result);
        break;
    case SceneType::DaySelect:
        afterDaySelect(result);
        break;
    case SceneType::Story:
        afterStory(result);
        break;
    case SceneType::Play:
        afterPlay(result);
        break;
    case SceneType::FailMenu:
        afterFailMenu(result);
        break;
    case SceneType::Settlement:
        if (result == SceneResult::Finished)
        {
            changeScene(storyFlow(m_currentFlow.day, StoryKind::Ending));
        }
        break;
    case SceneType::Ending:
        afterEnding(result);
        break;
    }
}

void Game::afterTitle(SceneResult result)
{
    if (result == SceneResult::Finished)
    {
        changeScene(GameFlow{SceneType::DaySelect});
    }
    else if (result == SceneResult::ShowHelp)
    {
        changeScene(GameFlow{SceneType::Help});
    }
    else if (result == SceneResult::ShowRanking)
    {
        changeScene(GameFlow{SceneType::Ranking});
    }
    else if (result == SceneResult::ShowSettings)
    {
        changeScene(GameFlow{SceneType::Settings});
    }
}

void Game::afterDaySelect(SceneResult result)
{
    if (result == SceneResult::Finished)
    {
        startDay(m_context.selectedDay());
    }
    else if (result == SceneResult::LeaveWork)
    {
        changeScene(GameFlow{SceneType::Settlement});
    }
    else if (result == SceneResult::Back)
    {
        changeScene(GameFlow{SceneType::Title});
    }
}

void Game::afterStory(SceneResult result)
{
    if (result != SceneResult::Finished)
    {
        return;
    }
    const int day = m_currentFlow.day;
    switch (m_currentFlow.story)
    {
    case StoryKind::DayStart:
        changeScene(GameFlow{SceneType::Play, day});
        break;
    case StoryKind::DayClear:
        // 4일차를 깨도 근무일 선택으로: 다른 날을 다시 해서 기록을 올리거나 [퇴근하기]로 정산한다 (모두 깼으면 커서가 퇴근하기)
        changeScene(GameFlow{SceneType::DaySelect});
        break;
    case StoryKind::DayFail:
        changeScene(GameFlow{SceneType::FailMenu, day});
        break;
    case StoryKind::Ending:
        changeScene(GameFlow{SceneType::Ending});
        break;
    }
}

void Game::afterPlay(SceneResult result)
{
    const int day = m_currentFlow.day;
    if (result == SceneResult::Cleared)
    {
        if (m_isReplay)
        {
            changeScene(GameFlow{SceneType::DaySelect});   // 이미 본 완료 대사는 다시 보여 주지 않는다
        }
        else
        {
            changeScene(storyFlow(day, StoryKind::DayClear));
        }
    }
    else if (result == SceneResult::Failed)
    {
        // 실패 대사는 그날에 들어와 처음 실패했을 때 한 번만. [다시 하기]로 또 실패하면 바로 실패 메뉴로
        if (m_isReplay || m_hasShownFailStory)
        {
            changeScene(GameFlow{SceneType::FailMenu, day});
        }
        else
        {
            m_hasShownFailStory = true;
            changeScene(storyFlow(day, StoryKind::DayFail));
        }
    }
    else if (result == SceneResult::Retry)
    {
        changeScene(GameFlow{SceneType::Play, day});
    }
    else if (result == SceneResult::Back)
    {
        changeScene(GameFlow{SceneType::DaySelect});
    }
}

void Game::afterFailMenu(SceneResult result)
{
    if (result == SceneResult::Retry)
    {
        changeScene(GameFlow{SceneType::Play, m_currentFlow.day});
    }
    else if (result == SceneResult::Back)
    {
        changeScene(GameFlow{SceneType::DaySelect});
    }
    else if (result == SceneResult::LeaveWork)
    {
        changeScene(GameFlow{SceneType::Settlement});
    }
}

void Game::afterEnding(SceneResult result)
{
    if (result != SceneResult::Finished)
    {
        return;
    }
    // 일당을 받은 날이 있고 시연 판이 아니면 랭킹에 이름을 남긴다. 아니면 바로 새 게임
    if (m_context.canEnterRanking())
    {
        changeScene(GameFlow{SceneType::NameInput});
    }
    else
    {
        finishRun();
    }
}

void Game::afterNameInput(SceneResult result)
{
    if (result == SceneResult::Finished)
    {
        GameFlow ranking{SceneType::Ranking};
        ranking.isAfterWork = true;
        changeScene(ranking);
    }
    else if (result == SceneResult::Back)
    {
        finishRun();   // 이름을 남기지 않고 끝냄
    }
}

void Game::afterRanking(SceneResult result)
{
    if (result != SceneResult::Finished)
    {
        return;
    }
    if (m_currentFlow.isAfterWork)
    {
        finishRun();
    }
    else
    {
        changeScene(GameFlow{SceneType::Title});
    }
}

void Game::startDay(int day)
{
    m_isReplay = m_context.workLog().day(day).cleared;
    m_hasShownFailStory = false;   // 근무일 선택에서 새로 들어올 때마다 처음부터
    if (m_isReplay)
    {
        changeScene(GameFlow{SceneType::Play, day});   // 이미 완료한 날: 같은 대사를 다시 보지 않고 바로 근무 안내
    }
    else
    {
        changeScene(storyFlow(day, StoryKind::DayStart));
    }
}

void Game::finishRun()
{
    m_context.startNewRun();   // 엔딩을 봤으면 다음 게임은 1일차부터
    changeScene(GameFlow{SceneType::Title});
}

void Game::changeScene(const GameFlow& next)
{
    // 새 장면을 먼저 만들고 나서 이전 장면을 정리한다.
    // 만들다 예외가 나면 이전 장면은 건드리지 않은 채 예외가 main까지 간다.
    std::unique_ptr<Scene> newScene = createScene(next);

    if (m_currentScene)
    {
        m_currentScene->onExit();
    }
    m_currentScene = std::move(newScene);   // 이전 장면은 여기서 unique_ptr가 자동으로 지운다 (가상 소멸자라 자식 소멸자까지)
    m_currentFlow = next;

    m_input.flush();   // 이전 장면에서 연타한 키가 새 장면으로 넘어오지 않게 버린다
    m_currentScene->onEnter();
}

std::unique_ptr<Scene> Game::createScene(const GameFlow& flow)
{
    switch (flow.type)
    {
    case SceneType::Title:
        return std::make_unique<TitleScene>(m_context);
    case SceneType::Help:
        return std::make_unique<HelpScene>(m_context);
    case SceneType::Settings:
        return std::make_unique<SettingsScene>(m_context);
    case SceneType::Ranking:
        return std::make_unique<RankingScene>(m_context, flow.isAfterWork);
    case SceneType::NameInput:
        return std::make_unique<NameInputScene>(m_context);
    case SceneType::DaySelect:
        return std::make_unique<DaySelectScene>(m_context);
    case SceneType::Play:
        return std::make_unique<PlayScene>(m_context, flow.day);
    case SceneType::FailMenu:
        return std::make_unique<FailMenuScene>(m_context, flow.day);
    case SceneType::Settlement:
        return std::make_unique<SettlementScene>(m_context);
    case SceneType::Ending:
        return std::make_unique<EndingScene>(m_context);
    case SceneType::Story:
        if (flow.story == StoryKind::Ending)
        {
            // 엔딩 이름은 대사가 끝난 뒤 엔딩 화면에서 처음 보여 준다 (제목에서 먼저 알려 주지 않게)
            const Ending ending = m_context.workLog().ending();
            return std::make_unique<StoryScene>(m_context, "엔딩", Script::forEnding(ending), 0);   // 0: 엔딩 트럭 그림
        }
        return std::make_unique<StoryScene>(m_context, m_context.stage(flow.day).title(), Script::forDay(flow.day, momentOf(flow.story)),
                                            flow.day);
    }
    throw std::logic_error("Game::createScene: 알 수 없는 SceneType");
}
