#include "StoryScene.h"

#include <stdexcept>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

static const int kScreenWidth = 80;

// 대사 창 (기획안: 화면 아래 (2, 18) ~ (77, 22))
static const Point kBoxPos = {2, 18};
static const int kBoxWidth = 76;
static const int kBoxHeight = 5;
static const Point kNamePos = {5, 19};
static const Point kTextPos = {5, 20};
static const Point kCursorPos = {73, 21};
static const int kBlinkHalfMs = 500;

// 장면 분위기용 아스키 아트 (ASCII만 써서 어떤 인코딩·터미널에서도 폭이 같다)
static const char* const kTruck[] = {
    " ______________________________________",
    "|                                      |\\________",
    "|   GREENJOA LOGISTICS    HANBIT HUB   |   ____  \\",
    "|                                      |  |    |  \\",
    "|______________________________________|__|____|___\\",
    "     (@)    (@)               (@)          (@)",
};
static const int kTruckLines = 6;
static const int kTruckWidth = 52;   // 가장 긴 줄의 폭 → 그림 전체를 한 덩어리로 가운데에 놓는다
static const int kTruckTop = 6;

static void drawCentered(Renderer& renderer, int y, const std::string& text, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(text, 0, kScreenWidth), y}, text, color);
}

StoryScene::StoryScene(GameContext& context, const std::string& heading, const std::vector<DialogueLine>& lines)
    : m_context(context)
    , m_heading(heading)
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
    const int dtMs = m_timer.tick();
    m_typer.update(dtMs);
    m_blinkMs += dtMs;

    Command command = input.poll();
    while (command != Command::None)
    {
        if (command == Command::Cancel)
        {
            return SceneResult::Finished;   // 건너뛰기
        }
        if (command == Command::Confirm || command == Command::Drop)
        {
            if (!m_typer.isFinished())
            {
                m_typer.finish();   // 글자가 나오는 중이면 먼저 한 번에 다 보여준다
            }
            else
            {
                m_context.sound.play(Sfx::Dialog);
                if (m_index + 1 >= static_cast<int>(m_lines.size()))
                {
                    return SceneResult::Finished;
                }
                showLine(m_index + 1);
            }
        }
        command = input.poll();
    }
    return SceneResult::Ongoing;
}

void StoryScene::render(Renderer& renderer) const
{
    drawCentered(renderer, 2, m_heading, Color::White);

    const int artX = (kScreenWidth - kTruckWidth) / 2;
    for (int i = 0; i < kTruckLines; ++i)
    {
        renderer.drawText(Point{artX, kTruckTop + i}, kTruck[i], Color::DarkGray);
    }

    const DialogueLine& line = m_lines[m_index];
    renderer.drawFrame(kBoxPos, kBoxWidth, kBoxHeight, Color::Gray);

    // 지문·독백은 이름 없이 회색, 대사는 화자 이름을 화자 색으로
    const bool isNarration = line.speaker == Speaker::Narration;
    if (!isNarration)
    {
        renderer.drawText(kNamePos, Script::speakerName(line.speaker), Script::speakerColor(line.speaker));
    }
    renderer.drawText(kTextPos, m_typer.visibleText(), isNarration ? Color::Gray : Color::White);

    const std::string page = std::to_string(m_index + 1) + " / " + std::to_string(m_lines.size());
    renderer.drawText(Point{kBoxPos.x + kBoxWidth - 4 - TextUtil::displayWidth(page), kNamePos.y}, page, Color::DarkGray);

    // 글자가 다 나오면 ▼가 깜빡인다
    if (m_typer.isFinished() && (m_blinkMs / kBlinkHalfMs) % 2 == 0)
    {
        renderer.drawText(kCursorPos, "▼", Color::White);
    }

    drawCentered(renderer, 23, "Enter 다음    Esc 건너뛰기", Color::DarkGray);
}

void StoryScene::showLine(int index)
{
    m_index = index;
    m_typer.start(m_lines[index].text);
    m_blinkMs = 0;
}
