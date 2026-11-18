#include "EndingScene.h"

#include <string>
#include <string_view>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"
#include "../story/Script.h"

namespace
{
    constexpr int kScreenWidth = 80;

    void drawCentered(Renderer& renderer, int y, std::string_view s, Color color)
    {
        renderer.drawText(Point{text::centerX(s, 0, kScreenWidth), y}, s, color);
    }

    std::string_view endingLetter(Ending ending)
    {
        switch (ending)
        {
        case Ending::A:
            return "엔딩 A";
        case Ending::B:
            return "엔딩 B";
        case Ending::C:
            return "엔딩 C";
        }
        return "엔딩";
    }
}

EndingScene::EndingScene(GameContext& context)
    : m_context(context)
    , m_ending(context.workLog.ending())
{
}

void EndingScene::onEnter()
{
    m_context.sound.play(Sfx::Ending);
}

SceneResult EndingScene::update(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Confirm)
        {
            return SceneResult::Finished;
        }
    }
    return SceneResult::Ongoing;
}

void EndingScene::render(Renderer& renderer) const
{
    const WorkLog& log = m_context.workLog;
    const Color accent = m_ending == Ending::C ? Color::Gray : Color::Yellow;

    renderer.drawFrame(Point{16, 7}, 48, 9, accent);
    drawCentered(renderer, 9, endingLetter(m_ending), Color::White);
    drawCentered(renderer, 11, script::endingTitle(m_ending), accent);
    drawCentered(renderer, 13, "총점 " + text::formatNumber(log.totalScore()) + "  ·  파손 " + std::to_string(log.totalBreaks()) + "회",
                 Color::Gray);
    drawCentered(renderer, 18, "플레이해 주셔서 감사합니다.", Color::Gray);
    drawCentered(renderer, 21, "Enter 타이틀로", Color::DarkGray);
}
