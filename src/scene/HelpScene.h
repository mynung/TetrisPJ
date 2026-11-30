#pragma once
#include <string>
#include <vector>

#include "Scene.h"
#include "../GameContext.h"

// 게임 설명 한 줄. glyph가 있으면 그 글자를 glyphColor로 먼저 그리고 text를 이어 그린다 (박스 쪽)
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

// 게임 설명 (타이틀 메뉴). 여러 쪽을 ←→로 넘겨 본다: 조작 / 박스 / 일당·엔딩 / 근무일.
// 박스·근무일 쪽은 스테이지 데이터의 박스 견본·목표·기믹이 스스로 설명하게 해서 만든다,
// 일당 쪽 숫자는 규칙 클래스의 상수에서 읽는다 → 박스를 더하거나 값을 바꿔도 이 장면은 고치지 않는다.
class HelpScene : public Scene
{
public:
    explicit HelpScene(GameContext& context);

    SceneResult update(InputHandler& input) override;   // ←→ 쪽 넘기기, Esc 뒤로 (Back)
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
