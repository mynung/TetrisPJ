#pragma once
#include <vector>

#include "Scene.h"
#include "../GameContext.h"

// 근무일 선택. 처음엔 1일차만 열려 있고, 클리어하면 다음 날이 열린다. 클리어한 날은 다시 할 수 있다.
// 설정에서 시연 모드를 켜면 모든 날이 열린다 (발표 시연용).
// 맨 아래 "퇴근하기"를 고르면 지금까지 한 날로 일당을 정산하고 엔딩(C)으로 간다.
//
// 고른 날짜는 GameContext::selectedDay에 남기고 Finished를 알린다 → 다음 장면은 Game이 정한다.
class DaySelectScene : public Scene
{
public:
    explicit DaySelectScene(GameContext& context);

    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    // 고를 수 있는 항목: 열린 근무일들 + 퇴근하기
    struct Item
    {
        int day;   // 0이면 퇴근하기
    };

    bool isOpen(int day) const;   // 고를 수 있는 날인가 (전날을 클리어했거나 시연 모드)

    GameContext& m_context;
    std::vector<Item> m_items;
    int m_cursor = 0;
};
