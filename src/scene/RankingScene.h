#pragma once
#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 일당 랭킹 (상위 10명)
class RankingScene : public Scene
{
public:
    // isAfterEntry: 엔딩 뒤 이름을 남기고 왔나
    RankingScene(GameContext& context, bool isAfterEntry);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
    bool m_isAfterEntry;
    FrameTimer m_timer;
    int m_blinkMs = 0;   // 방금 등록한 줄 깜빡임
};
