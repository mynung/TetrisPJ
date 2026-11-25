#pragma once
#include <vector>

#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 일당 정산서. 근무한 날마다 결과·출고·수당·파손·재작업·일당을 보여주고 맨 아래에 합계를 넣는다.
// 표는 한 줄씩 0.3초 간격으로 나타난다. 다 나온 뒤 Enter를 누르면 Finished (→ 엔딩 → 이름 입력·랭킹).
class SettlementScene : public Scene
{
public:
    explicit SettlementScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    int revealedRows() const;   // 지금까지 나타난 줄 수 (근무일 줄 + 합계 줄)
    int totalRows() const;

    GameContext& m_context;
    std::vector<int> m_days;    // 정산서에 나올 날 (근무하지 않은 날은 빠진다)
    FrameTimer m_timer;
    int m_elapsedMs = 0;
    bool m_isShowingAll = false;   // Enter로 남은 줄을 한 번에 보여줌
};
