#pragma once
#include "Scene.h"
#include "../GameContext.h"

// 엔딩 대사가 끝난 뒤 화면 가운데에 엔딩 제목을 띄운다. Enter → Finished (→ 타이틀, 새 게임)
class EndingScene : public Scene
{
public:
    explicit EndingScene(GameContext& context);

    void onEnter() override;   // 엔딩 효과음
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
    Ending m_ending;
};
