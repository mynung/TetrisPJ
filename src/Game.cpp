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

// 대화 장면 정보 하나 (handleResult에서 자주 써서 짧게)
static GameFlow storyFlow(int day, StoryKind kind)
{
    return GameFlow{SceneType::Story, day, kind};
}

Game::Game()
    : m_context()
    , m_renderer(createPlatformRenderer())   // 추상 타입으로 들고, 구체 타입은 createPlatformRenderer 한 곳에서만 정한다
{
    changeScene(GameFlow{SceneType::Title, 1});   // 첫 장면도 일반 전환과 같은 경로로 시작 → onEnter가 빠짐없이 불림
}

void Game::play()
{
    while (m_isRunning)
    {
        // Game은 지금 장면이 Title인지 Play인지 모른다. Scene 인터페이스로만 호출 (다형성)
        const SceneResult result = m_currentScene->update(m_input);

        // 장면은 매 프레임 자기 화면 전체를 그린다. 실제 콘솔에는 바뀐 칸만 출력된다(더블 버퍼링)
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

    // 장면 전환 표 (기획안 "장면 흐름"):
    //   타이틀 ─ 근무 시작 → 근무일 선택 → 시작 대사 → 플레이(설명 페이지부터)
    //         ├ 게임 설명 / 일당 랭킹 / 설정 → 타이틀
    //   플레이 ─ 클리어 → 클리어 대사 → (4일차면 정산, 아니면 근무일 선택)
    //         └ 실패   → 실패 대사   → [다시 하기 → 플레이 / 근무일 선택]
    //   근무일 선택의 퇴근하기 → 정산 → 엔딩 대사 → 엔딩 제목 → 이름 입력 → 랭킹 → 타이틀(새 게임)
    const int day = m_currentFlow.day;
    const int lastDay = m_context.dayCount();

    switch (m_currentFlow.type)
    {
    case SceneType::Title:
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
        break;

    case SceneType::Help:
    case SceneType::Settings:
        if (result == SceneResult::Back || result == SceneResult::Finished)
        {
            changeScene(GameFlow{SceneType::Title});
        }
        break;

    case SceneType::Ranking:
        if (result == SceneResult::Finished)
        {
            if (m_currentFlow.isAfterWork)
            {
                finishRun();
            }
            else
            {
                changeScene(GameFlow{SceneType::Title});
            }
        }
        break;

    case SceneType::NameInput:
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
        break;

    case SceneType::DaySelect:
        if (result == SceneResult::Finished)
        {
            changeScene(storyFlow(m_context.selectedDay, StoryKind::DayStart));
        }
        else if (result == SceneResult::LeaveWork)
        {
            changeScene(GameFlow{SceneType::Settlement});
        }
        else if (result == SceneResult::Back)
        {
            changeScene(GameFlow{SceneType::Title});
        }
        break;

    case SceneType::Story:
        if (result != SceneResult::Finished)
        {
            break;
        }
        switch (m_currentFlow.story)
        {
        case StoryKind::DayStart:
            changeScene(GameFlow{SceneType::Play, day});
            break;
        case StoryKind::DayClear:
            changeScene(day >= lastDay ? GameFlow{SceneType::Settlement} : GameFlow{SceneType::DaySelect});
            break;
        case StoryKind::DayFail:
            changeScene(GameFlow{SceneType::FailMenu, day});
            break;
        case StoryKind::Ending:
            changeScene(GameFlow{SceneType::Ending});
            break;
        }
        break;

    case SceneType::Play:
        if (result == SceneResult::Cleared)
        {
            changeScene(storyFlow(day, StoryKind::DayClear));
        }
        else if (result == SceneResult::Failed)
        {
            changeScene(storyFlow(day, StoryKind::DayFail));
        }
        else if (result == SceneResult::Retry)
        {
            changeScene(GameFlow{SceneType::Play, day});
        }
        else if (result == SceneResult::Back)
        {
            changeScene(GameFlow{SceneType::DaySelect});
        }
        break;

    case SceneType::FailMenu:
        if (result == SceneResult::Retry)
        {
            changeScene(GameFlow{SceneType::Play, day});
        }
        else if (result == SceneResult::Back)
        {
            changeScene(GameFlow{SceneType::DaySelect});
        }
        break;

    case SceneType::Settlement:
        if (result == SceneResult::Finished)
        {
            changeScene(storyFlow(day, StoryKind::Ending));
        }
        break;

    case SceneType::Ending:
        if (result == SceneResult::Finished)
        {
            // 일당을 받은 날이 있으면 랭킹에 이름을 남기고, 하루도 일하지 않았으면 바로 새 게임
            if (m_context.totalWage() > 0)
            {
                changeScene(GameFlow{SceneType::NameInput});
            }
            else
            {
                finishRun();
            }
        }
        break;
    }
}

void Game::finishRun()
{
    m_context.workLog.reset();   // 엔딩을 봤으면 다음 게임은 1일차부터
    m_context.lastRank = -1;
    changeScene(GameFlow{SceneType::Title});
}

void Game::changeScene(const GameFlow& next)
{
    // 새 장면을 "먼저" 만든다.
    // 생성 중 예외가 나면 기존 장면은 onExit도 안 불리고 그대로 남는다 → 반쯤 바뀐 상태가 생기지 않음.
    std::unique_ptr<Scene> newScene = createScene(next);

    if (m_currentScene)
    {
        m_currentScene->onExit();
    }
    m_currentScene = std::move(newScene);   // 이전 장면은 여기서 unique_ptr가 자동으로 delete (가상 소멸자 덕분에 자식 소멸자까지)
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
        return std::make_unique<RankingScene>(m_context);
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
            const Ending ending = m_context.workLog.ending();
            return std::make_unique<StoryScene>(m_context, "엔딩 · " + Script::endingTitle(ending),
                                                Script::forEnding(ending), 0);   // 0: 엔딩 트럭 그림
        }
        {
            const StoryMoment moment = flow.story == StoryKind::DayClear ? StoryMoment::Clear
                                     : flow.story == StoryKind::DayFail  ? StoryMoment::Fail
                                                                         : StoryMoment::Start;
            return std::make_unique<StoryScene>(m_context, m_context.stage(flow.day).title(), Script::forDay(flow.day, moment),
                                                flow.day);
        }
    }
    throw std::logic_error("Game::createScene: 알 수 없는 SceneType");
}
