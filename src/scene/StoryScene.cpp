#include "StoryScene.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <string_view>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

namespace
{
    using std::chrono::milliseconds;

    constexpr int kScreenWidth = 80;

    // 대사 창 (기획안: 화면 아래 (2, 18) ~ (77, 22))
    constexpr Point kBoxPos{2, 18};
    constexpr int kBoxWidth = 76;
    constexpr int kBoxHeight = 5;
    constexpr Point kNamePos{5, 19};
    constexpr Point kTextPos{5, 20};
    constexpr Point kCursorPos{73, 21};
    constexpr milliseconds kBlinkHalf{500};

    // 장면 분위기용 아스키 아트 (ASCII만 써서 어떤 인코딩·터미널에서도 폭이 같다)
    constexpr std::array<std::string_view, 6> kTruck{
        " ______________________________________",
        "|                                      |\\________",
        "|   GREENJOA LOGISTICS    HANBIT HUB   |   ____  \\",
        "|                                      |  |    |  \\",
        "|______________________________________|__|____|___\\",
        "     (@)    (@)               (@)          (@)",
    };
    constexpr int kTruckTop = 6;

    void drawCentered(Renderer& renderer, int y, std::string_view s, Color color)
    {
        renderer.drawText(Point{text::centerX(s, 0, kScreenWidth), y}, s, color);
    }
}

StoryScene::StoryScene(GameContext& context, std::string heading, const std::vector<DialogueLine>& lines)
    : m_context(context)
    , m_heading(std::move(heading))
    , m_lines(lines)
{
    if (m_lines.empty())
    {
        throw std::invalid_argument("StoryScene: 보여줄 대사가 없다");
    }
    showLine(0);
}

void StoryScene::onEnter()
{
    m_timer.reset();
}

SceneResult StoryScene::update(InputHandler& input)
{
    const milliseconds dt = m_timer.tick();
    m_typer.update(dt);
    m_blink += dt;

    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Cancel)
        {
            return SceneResult::Finished;   // 건너뛰기
        }
        if (command != Command::Confirm && command != Command::Drop)
        {
            continue;
        }
        if (!m_typer.isFinished())
        {
            m_typer.finish();   // 글자가 나오는 중이면 먼저 한 번에 다 보여준다
            continue;
        }
        m_context.sound.play(Sfx::Dialog);
        if (m_index + 1 >= m_lines.size())
        {
            return SceneResult::Finished;
        }
        showLine(m_index + 1);
    }
    return SceneResult::Ongoing;
}

void StoryScene::render(Renderer& renderer) const
{
    drawCentered(renderer, 2, m_heading, Color::White);

    // 그림은 줄마다 길이가 달라서, 가장 긴 줄 기준으로 한 덩어리째 가운데에 놓는다
    int artWidth = 0;
    for (std::string_view line : kTruck)
    {
        artWidth = std::max(artWidth, text::displayWidth(line));
    }
    const int artX = (kScreenWidth - artWidth) / 2;
    for (std::size_t i = 0; i < kTruck.size(); ++i)
    {
        renderer.drawText(Point{artX, kTruckTop + static_cast<int>(i)}, kTruck[i], Color::DarkGray);
    }

    const DialogueLine& line = m_lines[m_index];
    renderer.drawFrame(kBoxPos, kBoxWidth, kBoxHeight, Color::Gray);

    // 지문·독백은 이름 없이 회색, 대사는 화자 이름을 화자 색으로
    const bool isNarration = line.speaker == Speaker::Narration;
    if (!isNarration)
    {
        renderer.drawText(kNamePos, script::speakerName(line.speaker), script::speakerColor(line.speaker));
    }
    renderer.drawText(kTextPos, m_typer.visibleText(), isNarration ? Color::Gray : Color::White);

    const std::string page = std::to_string(m_index + 1) + " / " + std::to_string(m_lines.size());
    renderer.drawText(Point{kBoxPos.x + kBoxWidth - 4 - text::displayWidth(page), kNamePos.y}, page, Color::DarkGray);

    // 글자가 다 나오면 ▼가 깜빡인다
    if (m_typer.isFinished() && (m_blink / kBlinkHalf) % 2 == 0)
    {
        renderer.drawText(kCursorPos, "▼", Color::White);
    }

    drawCentered(renderer, 23, "Enter 다음    Esc 건너뛰기", Color::DarkGray);
}

void StoryScene::showLine(std::size_t index)
{
    m_index = index;
    m_typer.start(m_lines[index].text);
    m_blink = milliseconds{0};
}
