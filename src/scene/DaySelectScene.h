#pragma once
#include <vector>

#include "MenuCursor.h"
#include "Scene.h"
#include "../GameContext.h"

// 근무일 선택. 완료하면 다음 날이 열리고, [퇴근하기]로 정산한다
class DaySelectScene : public Scene
{
public:
    explicit DaySelectScene(GameContext& context);

    SceneResult update(InputHandler& input) override;   // Finished, LeaveWork, Back
    void render(Renderer& renderer) const override;

private:
    bool isOpen(int day) const;   // 고를 수 있는 날인가
    int cursorDay() const;        // 커서가 가리키는 날 (0이면 퇴근하기)

    GameContext& m_context;
    std::vector<int> m_days;        // 열린 날 + 마지막에 0(퇴근하기)
    MenuCursor m_cursor;
    bool m_isAskingLeave = false;   // 퇴근 확인을 묻는 중
};
