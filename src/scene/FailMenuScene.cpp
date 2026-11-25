#include "FailMenuScene.h"

#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

static const Point kFrame = {20, 8};
static const int kWidth = 40;
static const int kHeight = 9;
static const char* const kOptions[] = {"다시 하기", "근무일 선택"};
static const int kOptionCount = 2;

static void drawCentered(Renderer& renderer, int y, const std::string& s, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(s, kFrame.x, kWidth), y}, s, color);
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
    drawCentered(renderer, kFrame.y + 3, "오늘 기록 " + TextUtil::formatNumber(rec.score) + "점 · 재작업 " + std::to_string(rec.retries()) + "회", Color::Gray);

    std::string line;
    for (int i = 0; i < kOptionCount; ++i)
    {
        line += std::string(i == m_cursor ? "> " : "  ") + kOptions[i] + "   ";
    }
    drawCentered(renderer, kFrame.y + 5, line, Color::Yellow);
    drawCentered(renderer, kFrame.y + kHeight + 1, "←→ 선택    Enter 확인", Color::DarkGray);
}
