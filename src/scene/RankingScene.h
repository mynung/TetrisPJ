#pragma once
#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 일당 랭킹 (상위 10명). 타이틀 메뉴에서도, 엔딩 뒤 이름을 남긴 다음에도 같은 장면을 쓴다.
// 이름을 막 남겼으면 그 줄을 강조하고, 10위 안에 못 들었으면 그렇다고 알려 준다.
class RankingScene : public Scene
{
public:
    // isAfterEntry: 엔딩 뒤 이름을 남기고 왔나 (GameContext::lastRank를 보고 강조·안내를 한다)
    RankingScene(GameContext& context, bool isAfterEntry);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;   // Enter·Esc → Finished
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
    bool m_isAfterEntry;
    FrameTimer m_timer;
    int m_blinkMs = 0;   // 방금 등록한 줄 깜빡임
};
