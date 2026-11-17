#pragma once
#include <chrono>
#include <memory>

#include "scene/Scene.h"
#include "render/Renderer.h"
#include "input/InputHandler.h"

using namespace std;

// 만들 장면 하나의 정보: 어떤 종류의 장면을, 몇 번으로 만들지.
// 예) { SceneType::Play, 0 } → 0번 스테이지부터 시작하는 플레이 장면
struct GameFlow
{
    SceneType type = SceneType::Title;
    int num = 0; // 스테이지 번호 또는 스토리 번호 (번호가 필요 없는 장면은 0)
};

// 프로그램 전체 흐름 관리자.
// "지금 어떤 장면인지" 들고 있고, 그 장면을 매 프레임 돌리며, 장면 전환을 처리한다.
// 테트리스 규칙(Board, Box, 점수)은 전혀 모른다 → 그건 PlayScene의 몫.
class Game
{
private:
    // 장면이 알려 준 결과를 보고 다음에 할 일을 정한다.
    // 장면 전환 분기는 전부 이 함수 한 곳에 모여 있다.
    void handleResult(SceneResult result);

    // 지금 장면을 next로 교체한다.
    void changeScene(const GameFlow &next);

    // GameFlow → 실제 장면 객체. 구체 장면 클래스(TitleScene, PlayScene...)를 아는 유일한 곳.
    // 새 장면을 추가하면 SceneType, 이 함수, handleResult의 분기만 고치면 된다.
    unique_ptr<Scene> createScene(const GameFlow &step);

    // ---- 여러 장면이 함께 쓰는 것: 장면보다 오래 살아야 하므로 Game이 소유 ----
    unique_ptr<Renderer> m_renderer; // 추상 Renderer로 들고, 생성할 때 ConsoleRenderer를 넣는다 (B와 확정)
    InputHandler m_input;

    unique_ptr<Scene> m_currentScene;
    GameFlow m_currentFlow;  // 지금 장면이 무엇인지 기억한다 (handleResult가 분기할 때 기준)
    bool m_isRunning = true;

    // 한 프레임 간격 (원본 Sleep(15)). 매직 넘버 대신 이름 있는 상수로.
    static constexpr chrono::milliseconds kFrameInterval{15};

public:
    Game();

    // Game은 프로그램에 하나만 있고, 복사되면 장면·출력 장치가 둘로 갈라지므로 복사를 막는다.
    // (unique_ptr 멤버 때문에 어차피 복사가 안 되지만, 의도를 코드로 드러내기 위해 명시)
    Game(const Game &) = delete;
    Game &operator=(const Game &) = delete;

    void play(); // 메인 루프. Quit 결과를 받을 때까지 반복
};
