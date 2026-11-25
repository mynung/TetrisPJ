#pragma once
#include <string>

#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"

// 엔딩 뒤 랭킹에 남길 이름 입력. 영문·숫자 최대 8글자.
// Enter: 랭킹에 등록 → Finished (→ 랭킹 화면). Esc: 등록하지 않고 넘어감 → Back
class NameInputScene : public Scene
{
public:
    explicit NameInputScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    GameContext& m_context;
    std::string m_name;
    std::string m_message;   // "이름을 한 글자 이상 입력하세요" 같은 안내 (없으면 빈 문자열)
    FrameTimer m_timer;
    int m_blinkMs = 0;       // 입력 칸 커서 깜빡임
};
