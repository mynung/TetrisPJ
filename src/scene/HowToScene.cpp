#include "HowToScene.h"

#include <array>
#include <string>
#include <string_view>

#include "../board/Cell.h"
#include "../input/InputHandler.h"
#include "../play/ScoreKeeper.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

namespace
{
    constexpr int kScreenWidth = 80;
    constexpr int kLeft = 8;             // 항목 제목(조작법, 박스)이 시작하는 칸
    constexpr int kBodyLeft = 10;        // 각 항목의 내용이 시작하는 칸

    // 화면 데이터와 그리는 코드를 분리. 문구만 수정하기 용이하다.
    constexpr int kStoryTop = 6;
    constexpr std::array<std::string_view, 2> kStory{
        "그린조아물류 한빛허브의 야간 상하차 알바, 4일간의 근무.",
        "박스를 빈틈없이 쌓아 끝까지 버티고 일당을 받아 내자.",
    };

    // 조작법. 앞 4개는 왼쪽 열, 나머지는 오른쪽 열에 그린다.
    struct KeyGuide
    {
        std::string_view key;
        std::string_view action;
    };
    constexpr int kControlsTop = 9;
    constexpr int kControlsPerColumn = 4;
    constexpr int kRightColumnX = 44;
    constexpr int kKeyWidth = 7;         // 키 이름 칸 폭 (화면 열 수)
    constexpr std::array<KeyGuide, 7> kControls{ {
        {"← →", "좌우 이동"},
        {"↑", "회전"},
        {"↓", "한 칸 내리기"},
        {"Space", "바로 내리기"},
        {"P", "일시정지"},
        {"Esc", "메뉴 · 뒤로"},
        {"Enter", "대사 넘기기 · 선택"},
    } };

    constexpr int kBoxesTop = 15;

    void drawCentered(Renderer& renderer, int y, std::string_view s, Color color)
    {
        renderer.drawText(Point{ text::centerX(s, 0, kScreenWidth), y }, s, color);
    }

    void drawHeading(Renderer& renderer, int y, std::string_view s)
    {
        renderer.drawText(Point{ kLeft, y }, s, Color::Yellow);
    }

    // 박스 한 줄: 박스 글자는 박스 색으로, 설명은 회색으로
    void drawBox(Renderer& renderer, int y, std::string_view glyph, Color color, const std::string& description)
    {
        renderer.drawText(Point{ kBodyLeft, y }, glyph, color);
        renderer.drawText(Point{ kBodyLeft + 3, y }, description, Color::Gray);
    }
}

HowToScene::HowToScene(GameContext& context)
    : m_context(context)
{
}

SceneResult HowToScene::update(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Confirm:
            m_context.sound.play(Sfx::Select);
            return SceneResult::Back;
        case Command::Cancel:
            return SceneResult::Back;
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void HowToScene::render(Renderer& renderer) const
{
    drawCentered(renderer, 1, "그린조아물류 한빛허브 야간조", Color::Yellow);
    drawCentered(renderer, 3, "게임 설명", Color::White);

    //drawHeading(renderer, kStoryTop, "[ 이야기 ]");
    for (std::size_t i = 0; i < kStory.size(); ++i)
    {
        //renderer.drawText(Point{ kBodyLeft, kStoryTop + 1 + static_cast<int>(i) }, kStory[i], Color::White);
        renderer.drawText(Point{ kBodyLeft, kStoryTop + static_cast<int>(i) }, kStory[i], Color::White);
    }

    drawHeading(renderer, kControlsTop, "[ 조작법 ]");
    for (std::size_t i = 0; i < kControls.size(); ++i)
    {
        const bool isLeft = static_cast<int>(i) < kControlsPerColumn;
        const int x = isLeft ? kBodyLeft : kRightColumnX;
        const int y = kControlsTop + 1 + static_cast<int>(i) % kControlsPerColumn;
        renderer.drawText(Point{ x, y }, text::padRight(kControls[i].key, kKeyWidth), Color::White);
        renderer.drawText(Point{ x + kKeyWidth + 1, y }, kControls[i].action, Color::Gray);
    }

    // 점수는 ScoreKeeper의 상수를 그대로 써서, 밸런싱으로 값이 바뀌어도 설명이 어긋나지 않게 한다
    drawHeading(renderer, kBoxesTop, "[ 박스 ]");
    drawBox(renderer, kBoxesTop + 1, glyphOf(CellKind::Normal), Color::White, "일반 박스");
    drawBox(renderer, kBoxesTop + 2, glyphOf(CellKind::Fragile), Color::DarkRed,
        "파손주의: Space로 내리꽂으면 깨진다  -" + std::to_string(ScoreKeeper::kBreakPenalty) + "점");
    drawBox(renderer, kBoxesTop + 3, glyphOf(CellKind::Frozen), Color::DarkSkyBlue,
        "냉동: 한 단에 " + std::to_string(ScoreKeeper::kFrozenBundleMinCells) + "칸 이상 모아 출고하면  +"
        + std::to_string(ScoreKeeper::kFrozenBundleBonus) + "점");

    drawCentered(renderer, 23, "Enter·Esc 타이틀로", Color::DarkGray);
}