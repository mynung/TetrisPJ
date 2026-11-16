#pragma once
#include <chrono>
#include <memory>

#include "scene/Scene.h"
#include "render/Renderer.h"
#include "input/InputHandler.h"

// 프로그램 전체 흐름 관리자.
// "지금 어떤 장면인지" 들고 있고, 그 장면을 매 프레임 돌리며, 장면 전환을 처리한다.
// 테트리스 규칙(Board, Box, 점수)은 전혀 모른다 → 그건 PlayScene의 몫.
class Game
{
private:
    void changeScene(SceneId next);

    // SceneId → 실제 장면 객체. 구체 장면 클래스(TitleScene, PlayScene...)를 아는 유일한 곳.
    // 새 장면을 추가하면 이 함수와 SceneId만 고치면 된다.
    std::unique_ptr<Scene> createScene(SceneId id);

    // ---- 여러 장면이 함께 쓰는 것: 장면보다 오래 살아야 하므로 Game이 소유 ----
    std::unique_ptr<Renderer> m_renderer; // 추상 Renderer로 들고, 생성할 때 ConsoleRenderer를 넣는다 (B와 확정)
    InputHandler m_input;

    std::unique_ptr<Scene> m_currentScene;
    bool m_isRunning = true;

    // 한 프레임 간격 (원본 Sleep(15)). 매직 넘버 대신 이름 있는 상수로.
    static constexpr std::chrono::milliseconds kFrameInterval{15};

public:
    Game();

    // Game은 프로그램에 하나만 있고, 복사되면 장면·출력 장치가 둘로 갈라지므로 복사를 막는다.
    // (unique_ptr 멤버 때문에 어차피 복사가 안 되지만, 의도를 코드로 드러내기 위해 명시)
    Game(const Game &) = delete;
    Game &operator=(const Game &) = delete;

    void play(); // 메인 루프. Quit 신호를 받을 때까지 반복
};
