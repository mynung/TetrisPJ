#pragma once
#include <string>
#include <vector>

#include "MenuCursor.h"
#include "Scene.h"
#include "../GameContext.h"

// 실패 뒤 선택 창: [다시 하기] [근무일 선택] [퇴근하기] + 공략
class FailMenuScene : public Scene
{
public:
    FailMenuScene(GameContext& context, int day);

    SceneResult update(InputHandler& input) override;   // Retry, Back, LeaveWork
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
    int m_day;
    const std::vector<std::string>& m_hints;   // Script의 static 데이터
    MenuCursor m_cursor;            // 0: 다시 하기, 1: 근무일 선택, 2: 퇴근하기
    bool m_isAskingLeave = false;   // 퇴근 확인을 묻는 중
};
