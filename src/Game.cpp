#include "Game.h"

#include <stdexcept>
#include <thread>

#ifdef _WIN32
#include "render/ConsoleRenderer.h"
#else
#include "render/AnsiRenderer.h"
#endif
#include "scene/TitleScene.h"
#include "scene/PlayScene.h"

namespace
{
    // 실행 환경에 맞는 렌더러를 만든다. 구체 렌더러 클래스를 아는 유일한 곳.
    // Windows: Windows 콘솔 API(ConsoleRenderer), macOS·Linux: ANSI 터미널(AnsiRenderer)
    std::unique_ptr<Renderer> createPlatformRenderer()
    {
#ifdef _WIN32
        return std::make_unique<ConsoleRenderer>();
#else
        return std::make_unique<AnsiRenderer>();
#endif
    }
}

Game::Game()
    : m_renderer(createPlatformRenderer())   // 추상 타입으로 들고, 구체 타입은 createPlatformRenderer 한 곳에서만 정한다
{
    changeScene(GameFlow{SceneType::Title, 0});    // 첫 장면도 일반 전환과 같은 경로로 시작 → onEnter가 빠짐없이 불림
}

void Game::play()
{
    while (m_isRunning)
    {
        // Game은 지금 장면이 Title인지 Play인지 모른다. Scene 인터페이스로만 호출 (다형성)
        const SceneResult result = m_currentScene->update(m_input);
        m_currentScene->render(*m_renderer);
        m_renderer->present();   // 장면이 그린 내용(뒤 버퍼)을 실제 콘솔에 반영. 바뀐 칸만 출력된다

        // 전환은 update/render가 끝난 뒤에만 한다.
        // update 도중에 장면을 지우면 실행 중인 자기 자신(this)을 삭제하는 셈이 되기 때문.
        handleResult(result);

        std::this_thread::sleep_for(kFrameInterval);    // 원본 Sleep(15). 표준 라이브러리라 Windows 헤더 불필요
    }
}

void Game::handleResult(SceneResult result)
{
    switch (result)
    {
    case SceneResult::Ongoing:
        break;  // 아무 일 없음. 지금 장면을 계속 돌린다

    case SceneResult::Finished:
        // 2주차(원본과 동일한 버전): 타이틀 → 플레이 → (플레이가 끝나면) 타이틀
        // TODO(3주차): 스테이지 선택·스토리 장면이 생기면 여기에 분기를 추가한다
        if (m_currentFlow.type == SceneType::Title)
        {
            changeScene(GameFlow{SceneType::Play, 0});
        }
        else
        {
            changeScene(GameFlow{SceneType::Title, 0});
        }
        break;

    case SceneResult::GameOver:
        changeScene(GameFlow{SceneType::Title, 0});
        break;

    case SceneResult::Quit:
        m_currentScene->onExit();
        m_isRunning = false;
        break;
    }
}

void Game::changeScene(const GameFlow &next)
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

    m_renderer->clear();   // 이전 장면이 그린 내용을 지운다 (다음 present 때 빈칸으로 반영)
    m_input.flush();       // 이전 장면에서 연타한 키가 새 장면으로 넘어오지 않게 버린다
    m_currentScene->onEnter(*m_renderer);
}

std::unique_ptr<Scene> Game::createScene(const GameFlow &step)
{
    switch (step.type)
    {
    case SceneType::Title:
        return std::make_unique<TitleScene>();
    case SceneType::Play:
        return std::make_unique<PlayScene>(step.num);   // 몇 번 스테이지부터 시작할지 넘긴다

    case SceneType::Story:    // TODO(D): StoryScene이 Scene을 상속하면 여기서 생성
    case SceneType::Ending:   // TODO(D): EndingScene도 동일
        throw std::logic_error("Game::createScene: 아직 연결되지 않은 장면");
    }
    throw std::logic_error("Game::createScene: 알 수 없는 SceneType");
}
