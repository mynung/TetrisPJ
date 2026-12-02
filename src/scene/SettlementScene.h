#pragma once
#include <vector>

#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 일당 정산서. 근무한 날마다 한 줄씩 나타나고 맨 아래에 합계
class SettlementScene : public Scene
{
public:
    explicit SettlementScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    int revealedRows() const;
    int totalRows() const;

    GameContext& m_context;
    std::vector<int> m_days;    // 근무한 날만
    FrameTimer m_timer;
    int m_elapsedMs = 0;
    bool m_isShowingAll = false;
};
