#pragma once
#include <string>
#include <vector>

#include "Scene.h"
#include "../GameContext.h"

// 엔딩 제목과 공략을 보여 준다
class EndingScene : public Scene
{
public:
    explicit EndingScene(GameContext& context);

    void onEnter() override;
    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    std::vector<std::string> nextTimeHints() const;

    GameContext& m_context;
    Ending m_ending;
};
