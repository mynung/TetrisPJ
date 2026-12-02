#pragma once
#include <string>
#include <vector>

#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"
#include "../render/TextEffect.h"
#include "../story/Script.h"

// 대화 장면. 대사를 한 줄씩 타자기 효과로 보여 준다 (Enter 다음 줄, Esc 건너뛰기)
class StoryScene : public Scene
{
public:
    // lines는 Script의 static 데이터. artDay: 트럭 그림 날짜 (0이면 엔딩)
    StoryScene(GameContext& context, const std::string& heading, const std::vector<DialogueLine>& lines, int artDay);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    void showLine(int index);

    GameContext& m_context;
    std::string m_heading;                       // 화면 위쪽 제목
    const std::vector<DialogueLine>& m_lines;
    int m_artDay;
    int m_index = 0;
    TextEffect m_typer;
    FrameTimer m_timer;
    int m_blinkMs = 0;                           // ▼ 깜빡임
};
