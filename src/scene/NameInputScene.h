#pragma once
#include <string>

#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 랭킹에 남길 이름 입력 (영문, 숫자 8글자까지)
class NameInputScene : public Scene
{
public:
    explicit NameInputScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
    std::string m_name;
    std::string m_message;   // 안내 문구 (없으면 빈 문자열)
    FrameTimer m_timer;
    int m_blinkMs = 0;
};
