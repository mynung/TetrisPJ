#include "FailMenuScene.h"

#include <array>
#include <string>
#include <string_view>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

namespace
{
    constexpr Point kFrame{20, 8};
    constexpr int kWidth = 40;
    constexpr int kHeight = 9;
    constexpr std::array<std::string_view, 2> kOptions{"다시 하기", "근무일 선택"};

    void drawCentered(Renderer& renderer, int y, std::string_view s, Color color)
    {
        renderer.drawText(Point{text::centerX(s, kFrame.x, kWidth), y}, s, color);
    }
}

FailMenuScene::FailMenuScene(GameContext& context, int day)
    : m_context(context)
    , m_day(day)
{
    (void)m_context.stage(day);   // 없는 날짜면 여기서 std::out_of_range
}

SceneResult FailMenuScene::update(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Left:
        case Command::Right:
        case Command::Up:
        case Command::Down:
            m_cursor = 1 - m_cursor;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Confirm:
            m_context.sound.play(Sfx::Select);
            return m_cursor == 0 ? SceneResult::Retry : SceneResult::Back;
        case Command::Cancel:
            return SceneResult::Back;
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void FailMenuScene::render(Renderer& renderer) const
{
    const DayRecord& rec = m_context.workLog.day(m_day);

    renderer.drawFrame(kFrame, kWidth, kHeight, Color::Red);
    drawCentered(renderer, kFrame.y + 2, m_context.stage(m_day).title(), Color::White);
    drawCentered(renderer, kFrame.y + 3, "오늘 기록 " + text::formatNumber(rec.score) + "점 · 재작업 " + std::to_string(rec.retries()) + "회", Color::Gray);

    std::string line;
    for (std::size_t i = 0; i < kOptions.size(); ++i)
    {
        const bool selected = static_cast<int>(i) == m_cursor;
        line += (selected ? "> " : "  ") + std::string(kOptions[i]) + "   ";
    }
    drawCentered(renderer, kFrame.y + 5, line, Color::Yellow);
    drawCentered(renderer, kFrame.y + kHeight + 1, "←→ 선택    Enter 확인", Color::DarkGray);
}
