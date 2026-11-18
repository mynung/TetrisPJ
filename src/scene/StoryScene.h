#pragma once
#include <chrono>
#include <string>
#include <vector>

#include "Scene.h"
#include "../GameContext.h"
#include "../common/FrameTimer.h"
#include "../render/TextEffect.h"
#include "../story/Script.h"

// 대화 장면. 대사 목록을 한 줄씩 타자기 효과로 보여준다.
// 어떤 대사를 보여줄지는 만드는 쪽(Game)이 정해서 넘긴다 → 근무 시작·클리어·실패·엔딩 대사를 모두 이 클래스 하나로 쓴다.
//
// Enter: 글자가 나오는 중이면 한 번에 다 보여주고, 다 나왔으면 다음 줄. 마지막 줄 다음은 Finished.
// Esc: 남은 대사를 건너뛴다.
class StoryScene : public Scene
{
public:
    // lines는 script 모듈의 정적 데이터를 가리킨다 (프로그램이 끝날 때까지 살아 있음).
    // 대사가 하나도 없으면 std::invalid_argument
    StoryScene(GameContext& context, std::string heading, const std::vector<DialogueLine>& lines);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    void showLine(std::size_t index);

    GameContext& m_context;
    std::string m_heading;                       // 화면 위쪽 제목 ("3일차 · 추석 대목")
    const std::vector<DialogueLine>& m_lines;
    std::size_t m_index = 0;
    TextEffect m_typer;
    FrameTimer m_timer;
    std::chrono::milliseconds m_blink{0};        // ▼ 깜빡임용 시계
};
