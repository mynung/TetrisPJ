#pragma once
#include <string>
#include <vector>

#include "Scene.h"
#include "../GameContext.h"

// 게임 설명 한 줄 (glyph가 있으면 먼저 그린다)
struct HelpLine
{
    std::string text;
    Color color = Color::Gray;
    std::string glyph;
    Color glyphColor = Color::Gray;
};

// 게임 설명 한 쪽 = 제목 + 줄들
struct HelpPage
{
    std::string title;
    std::vector<HelpLine> lines;
};

// 게임 설명 (←→로 쪽 넘기기). 박스, 근무일 쪽은 스테이지 데이터로 만든다
class HelpScene : public Scene
{
public:
    explicit HelpScene(GameContext& context);

    SceneResult update(InputHandler& input) override;
    void render(Renderer& renderer) const override;

private:
    void buildPages();
    HelpPage controlsPage() const;
    HelpPage boxesPage() const;
    HelpPage wagePage() const;
    HelpPage daysPage() const;

    GameContext& m_context;
    std::vector<HelpPage> m_pages;
    int m_page = 0;
};
