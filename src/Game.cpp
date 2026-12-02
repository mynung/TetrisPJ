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

// 실행 환경에 맞는 렌더러 (Windows 콘솔 / macOS/Linux ANSI 터미널)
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
    , m_renderer(createPlatformRenderer())
{
    changeScene(GameFlow{SceneType::Title});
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
        // 장면마다 자기 update, render가 불린다 (가상 함수)
        const SceneResult result = m_currentScene->update(m_input);

        m_renderer->clear();
        m_currentScene->render(*m_renderer);
        m_renderer->present();

        // update 중에 장면을 지우면 실행 중인 자신이 지워지므로 전환은 여기서 한다
        handleResult(result);

        Clock::sleepMs(kFrameIntervalMs);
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
        // 4일차를 깨도 근무일 선택으로 돌아간다 (정산은 [퇴근하기])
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
        // 실패 대사는 처음 실패했을 때 한 번만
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
        finishRun();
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
    m_hasShownFailStory = false;
    if (m_isReplay)
    {
        changeScene(GameFlow{SceneType::Play, day});   // 이미 완료한 날은 대사 없이 바로 플레이
    }
    else
    {
        changeScene(storyFlow(day, StoryKind::DayStart));
    }
}

void Game::finishRun()
{
    m_context.startNewRun();
    changeScene(GameFlow{SceneType::Title});
}

void Game::changeScene(const GameFlow& next)
{
    // 새 장면을 다 만든 뒤에 교체한다 (만들다 예외가 나도 이전 장면은 그대로)
    std::unique_ptr<Scene> newScene = createScene(next);

    if (m_currentScene)
    {
        m_currentScene->onExit();
    }
    m_currentScene = std::move(newScene);
    m_currentFlow = next;

    m_input.flush();   // 이전 장면에서 누른 키가 넘어오지 않게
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
            const Ending ending = m_context.workLog().ending();
            return std::make_unique<StoryScene>(m_context, "엔딩", Script::forEnding(ending), 0);   // 0: 엔딩 트럭 그림
        }
        return std::make_unique<StoryScene>(m_context, m_context.stage(flow.day).title(), Script::forDay(flow.day, momentOf(flow.story)),
                                            flow.day);
    }
    throw std::logic_error("Game::createScene: 알 수 없는 SceneType");
}
