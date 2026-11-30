#pragma once
#include <string>
#include <vector>

#include "MenuCursor.h"
#include "Scene.h"
#include "../GameContext.h"

// 실패 대사가 끝난 뒤의 선택 창: [다시 하기] [근무일 선택] [퇴근하기]
// 그날을 깨기 위한 공략(오 선배의 팁)도 함께 보여 준다. 다시 하기는 횟수 제한이 없다.
class FailMenuScene : public Scene
{
public:
    // day: 1부터. 없는 날짜면 std::out_of_range
    FailMenuScene(GameContext& context, int day);

    SceneResult update(InputHandler& input) override;   // Retry · Back(근무일 선택) · LeaveWork(퇴근)
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
    int m_day;
    const std::vector<std::string>& m_hints;   // Script의 static 데이터 (프로그램이 끝날 때까지 살아 있음)
    MenuCursor m_cursor;            // 0: 다시 하기, 1: 근무일 선택, 2: 퇴근하기
    bool m_isAskingLeave = false;   // [퇴근하기]를 한 번 눌러 확인을 묻는 중
};
