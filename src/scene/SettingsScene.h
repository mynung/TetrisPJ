#pragma once
#include "MenuCursor.h"
#include "Scene.h"
#include "../GameContext.h"

// 설정: 효과음, 시연 모드
class SettingsScene : public Scene
{
public:
    explicit SettingsScene(GameContext& context);

    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    void toggle();   // 켜짐 ↔ 꺼짐

    GameContext& m_context;
    MenuCursor m_cursor;   // 0: 효과음, 1: 시연 모드, 2: 돌아가기
};
