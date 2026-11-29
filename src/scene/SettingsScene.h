#pragma once
#include "MenuCursor.h"
#include "Scene.h"
#include "../GameContext.h"

// 설정 (타이틀 메뉴): 효과음 켜기·끄기, 시연 모드 켜기·끄기.
// 설정값은 GameContext에 있어서 이번 실행 동안 모든 장면에 적용된다.
class SettingsScene : public Scene
{
public:
    explicit SettingsScene(GameContext& context);

    SceneResult update(InputHandler& input) override;   // ↑↓ 고르기, Enter·←→ 바꾸기, Esc 뒤로 (Back)
    void render(Renderer& renderer) const override;

private:
    void toggle();   // 고른 항목을 켜짐 ↔ 꺼짐

    GameContext& m_context;
    MenuCursor m_cursor;   // 0: 효과음, 1: 시연 모드, 2: 돌아가기
};
