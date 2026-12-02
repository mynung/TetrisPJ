#pragma once
#include "MenuCursor.h"
#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 시작 화면: "상하차" 로고, 메뉴, 컨베이어로 트럭에 들어가는 박스들
class TitleScene : public Scene
{
public:
    explicit TitleScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    void drawLogo(Renderer& renderer) const;
    void drawConveyor(Renderer& renderer) const;

    GameContext& m_context;
    FrameTimer m_timer;
    int m_elapsedMs = 0;   // 장면에 들어온 뒤 지난 시간
    MenuCursor m_menu;
};
