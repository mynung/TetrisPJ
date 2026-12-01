#pragma once
#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 일당 랭킹 (상위 10명). 타이틀 메뉴에서도, 엔딩 뒤 이름을 남긴 다음에도 같은 장면을 쓴다.
// 이름을 막 남겼으면 그 줄을 강조한다 (GameContext::lastRank).
class RankingScene : public Scene
{
public:
    explicit RankingScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;   // Enter·Esc → Finished
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
    FrameTimer m_timer;
    int m_blinkMs = 0;   // 방금 등록한 줄 깜빡임
};
