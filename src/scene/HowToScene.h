#pragma once
#include "Scene.h"
#include "../GameContext.h"

// 게임 설명 화면. 타이틀의 [게임 설명]에서 들어온다.
// 간단한 이야기, 조작법, 박스 종류를 한 화면에 보여준다.
// 읽기만 하는 화면이므로 상태가 없다. Enter·Esc → Back (→ 타이틀)
class HowToScene : public Scene
{
public:
    explicit HowToScene(GameContext& context);

    SceneResult update(InputHandler& input) override;   // Enter·Esc → Back
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
};