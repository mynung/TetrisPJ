#pragma once
#include <array>
#include <chrono>

#include "Scene.h"
#include "../GameContext.h"
#include "../box/Shape.h"
#include "../common/FrameTimer.h"

// 시작 화면. 원본 show_logo()에 해당한다.
// 원본은 Sleep(100)으로 프로그램 전체를 멈춰 가며 로고를 한 줄씩 그렸고, 키 입력을 기다리는 동안 무한 루프를 돌았다.
// 여기서는 "시작한 뒤 얼마나 지났나"만 상태로 들고, 그 시간으로 몇 줄까지 보일지 계산한다.
// → 장면이 메인 루프를 붙잡지 않으므로 다른 장면과 같은 방식으로 Game이 관리할 수 있다.
class TitleScene : public Scene
{
public:
    explicit TitleScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;   // ↑↓ 선택, Enter 확인, Esc 종료
    void render(Renderer& renderer) const override;

private:
    struct Decoration
    {
        ShapeType shape = ShapeType::I;
        int rotation = 0;
    };

    void shuffleDecorations();

    GameContext& m_context;
    FrameTimer m_timer;
    std::chrono::milliseconds m_elapsed{0};      // 장면에 들어온 뒤 지난 시간 (로고 등장)
    std::chrono::milliseconds m_sinceShuffle{0};
    int m_menuIndex = 0;                          // 0: 게임 시작, 1: 게임 설명, 2: 종료
    std::array<Decoration, 4> m_decorations{};    // 아래쪽 장식 박스 4개 (0.6초마다 무작위로 바뀜)
};
