#include "FailMenuScene.h"

#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"
#include "../story/Script.h"

static const Point kFrame = {8, 5};
static const int kWidth = 64;
static const int kHeight = 13;
static const char* const kOptions[] = {"다시 하기", "근무일 선택"};
static const int kOptionCount = 2;

static void drawCentered(Renderer& renderer, int y, const std::string& s, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(s, kFrame.x, kWidth), y}, s, color);
}

FailMenuScene::FailMenuScene(GameContext& context, int day)
    : m_context(context)
    , m_day(day)
    , m_hints(Script::hintsForDay(day))   // 없는 날짜면 여기서 std::out_of_range
{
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
    const Stage& stage = m_context.stage(m_day);

    renderer.drawFrame(kFrame, kWidth, kHeight, Color::Red);
    drawCentered(renderer, kFrame.y + 1, stage.title(), Color::White);
    drawCentered(renderer, kFrame.y + 2, "오늘 최고 일당 " + TextUtil::formatNumber(WorkLog::wage(rec, stage.baseWage())) + "원 · 재작업 "
                 + std::to_string(rec.retries()) + "회", Color::Gray);

    // 다음 판을 위한 공략 (기획안: 실패했을 때 클리어 힌트)
    renderer.drawText(Point{kFrame.x + 4, kFrame.y + 4}, "[오 선배의 팁]", Color::Green);
    int y = kFrame.y + 5;
    for (const std::string& hint : m_hints)
    {
        renderer.drawText(Point{kFrame.x + 6, y}, hint, Color::White);
        ++y;
    }

    std::string line;
    for (int i = 0; i < kOptionCount; ++i)
    {
        line += std::string(i == m_cursor ? "> " : "  ") + kOptions[i] + "   ";
    }
    drawCentered(renderer, kFrame.y + 9, line, Color::Yellow);
    drawCentered(renderer, kFrame.y + kHeight + 1, "←→ 선택    Enter 확인", Color::DarkGray);
}
