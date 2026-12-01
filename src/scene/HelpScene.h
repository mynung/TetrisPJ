#pragma once
#include <string>
#include <vector>

#include "Scene.h"
#include "../GameContext.h"

// 게임 설명 (타이틀 메뉴). 여러 쪽을 ←→로 넘겨 본다: 조작 / 박스 / 일당·엔딩 / 근무일.
// 설명에 나오는 숫자(수당, 기본급, 목표)는 규칙 클래스의 상수와 스테이지 데이터에서 읽어 온다
// → 밸런싱으로 값을 바꿔도 설명이 저절로 따라간다.
class HelpScene : public Scene
{
public:
    explicit HelpScene(GameContext& context);

    SceneResult update(InputHandler& input) override;   // ←→ 쪽 넘기기, Esc 뒤로 (Back)
    void render(Renderer& renderer) const override;

private:
    // 설명 한 쪽 = 제목 + 줄들. 줄은 (글자, 색) 쌍
    struct HelpLine
    {
        std::string text;
        Color color = Color::Gray;
    };
    struct HelpPage
    {
        std::string title;
        std::vector<HelpLine> lines;
    };

    void buildPages();

    GameContext& m_context;
    std::vector<HelpPage> m_pages;
    int m_page = 0;
};
