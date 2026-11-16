#include "Game.h"

#include <stdexcept>
#include <thread>

#include "render/ConsoleRenderer.h"
#include "scene/TitleScene.h"
#include "scene/PlayScene.h"

Game::Game()
    : m_renderer(std::make_unique<ConsoleRenderer>())   // 추상 타입으로 들고, 구체 타입은 여기서 한 번만 정한다
{
    changeScene(SceneId::Title);    // 첫 장면도 일반 전환과 같은 경로로 시작 → onEnter가 빠짐없이 불림
}

void Game::play()
{
    while (m_isRunning)
    {
        // Game은 지금 장면이 Title인지 Play인지 모른다. Scene 인터페이스로만 호출 (다형성)
        const SceneId next = m_currentScene->update(m_input);
        m_currentScene->render(*m_renderer);

        // 전환은 update/render가 끝난 뒤에만 한다.
        // update 도중에 장면을 지우면 실행 중인 자기 자신(this)을 삭제하는 셈이 되기 때문.
        if (next != SceneId::Stay)
        {
            changeScene(next);
        }

        std::this_thread::sleep_for(kFrameInterval);    // 원본 Sleep(15). 표준 라이브러리라 Windows 헤더 불필요
    }
}

void Game::changeScene(SceneId next)
{
    if (next == SceneId::Quit)
    {
        if (m_currentScene)
        {
            m_currentScene->onExit();
        }
        m_isRunning = false;
        return;
    }

    // 새 장면을 "먼저" 만든다.
    // 생성 중 예외가 나면 기존 장면은 onExit도 안 불리고 그대로 남는다 → 반쯤 바뀐 상태가 생기지 않음.
    std::unique_ptr<Scene> newScene = createScene(next);

    if (m_currentScene)
    {
        m_currentScene->onExit();
    }
    m_currentScene = std::move(newScene);   // 이전 장면은 여기서 unique_ptr가 자동으로 delete (가상 소멸자 덕분에 자식 소멸자까지)

    m_renderer->clear();                    // TODO(B와 확정): Renderer에 화면 전체 지우기 함수 필요
    m_currentScene->onEnter(*m_renderer);
}

std::unique_ptr<Scene> Game::createScene(SceneId id)
{
    switch (id)
    {
        case SceneId::Title:
            return std::make_unique<TitleScene>();
        case SceneId::Play:
            return std::make_unique<PlayScene>();

        case SceneId::Story:    // TODO(D): StoryScene이 Scene을 상속하면 여기서 생성
        case SceneId::Ending:   // TODO(D): EndingScene도 동일
            throw std::logic_error("Game::createScene: 아직 연결되지 않은 장면");

        case SceneId::Stay:     // Stay/Quit은 장면이 아니라 신호. 여기로 오면 호출 쪽 버그
        case SceneId::Quit:
            break;
    }
    throw std::logic_error("Game::createScene: 장면으로 만들 수 없는 SceneId");
}
