#pragma once
#include <string>
#include <vector>

#include "Scene.h"
#include "../GameContext.h"

// 엔딩 대사가 끝난 뒤 화면 가운데에 엔딩 제목과 "다음엔 이렇게" 공략을 띄운다. Enter → Finished (→ 이름 입력, 또는 타이틀)
// 엔딩 C면 막힌 날의 공략, 엔딩 B면 엔딩 A까지 모자란 것을 알려 준다.
class EndingScene : public Scene
{
public:
    explicit EndingScene(GameContext& context);

    void onEnter() override;   // 엔딩 효과음
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    std::vector<std::string> nextTimeHints() const;

    GameContext& m_context;
    Ending m_ending;
};
