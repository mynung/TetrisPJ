#pragma once
#include <vector>

#include "MenuCursor.h"
#include "Scene.h"
#include "../GameContext.h"

// 근무일 선택. 처음엔 1일차만 열려 있고, 완료하면 다음 날이 열린다. 완료한 날은 다시 해서 기록을 올릴 수 있다.
// 설정에서 시연 모드를 켜면 모든 날이 열린다.
// 맨 아래 [퇴근하기]를 고르면 지금까지 일한 날로 일당을 정산하고 엔딩으로 간다 (4일을 다 못 끝냈으면 엔딩 C).
//
// 고른 날짜는 GameContext::selectDay로 남기고 Finished를 알린다 → 다음 장면은 Game이 정한다.
class DaySelectScene : public Scene
{
public:
    explicit DaySelectScene(GameContext& context);

    SceneResult update(InputHandler& input) override;   // Finished(근무일) · LeaveWork(퇴근) · Back(타이틀)
    void render(Renderer& renderer) const override;

private:
    bool isOpen(int day) const;   // 고를 수 있는 날인가 (전날을 완료했거나 시연 모드)
    int cursorDay() const;        // 커서가 가리키는 날. 0이면 퇴근하기

    GameContext& m_context;
    std::vector<int> m_days;        // 고를 수 있는 항목: 열린 근무일 번호들 + 마지막에 0(퇴근하기)
    MenuCursor m_cursor;
    bool m_isAskingLeave = false;   // [퇴근하기]를 한 번 눌러 "정말 퇴근할까?"를 묻는 중
};
