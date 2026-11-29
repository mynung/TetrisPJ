#pragma once
#include "MenuCursor.h"
#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 시작 화면. 원본 show_logo()에 해당한다.
// 원본은 Sleep(100)으로 프로그램 전체를 멈춰 가며 로고를 한 줄씩 그렸고, 키 입력을 기다리는 동안 무한 루프를 돌았다.
// 여기서는 "시작한 뒤 얼마나 지났나"만 상태로 들고, 그 시간으로 로고가 몇 줄 보일지, 컨베이어 위 박스가 어디 있을지 계산한다.
// → 장면이 메인 루프를 붙잡지 않으므로 다른 장면과 같은 방식으로 Game이 관리할 수 있다.
//
// 화면: 박스로 쌓은 "상하차" 글자 + 메뉴 + 컨베이어를 타고 트럭으로 들어가는 박스들
class TitleScene : public Scene
{
public:
    explicit TitleScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;   // ↑↓ 선택, Enter 확인, Esc는 [종료]로 커서만
    void render(Renderer& renderer) const override;

private:
    void drawLogo(Renderer& renderer) const;
    void drawConveyor(Renderer& renderer) const;

    GameContext& m_context;
    FrameTimer m_timer;
    int m_elapsedMs = 0;   // 장면에 들어온 뒤 지난 시간 (로고 등장, 컨베이어 움직임)
    MenuCursor m_menu;
};
