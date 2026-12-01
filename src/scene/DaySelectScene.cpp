#include "DaySelectScene.h"

#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

static const int kScreenWidth = 80;
static const int kListX = 12;
static const int kListTop = 6;
static const int kRowGap = 2;

static void drawCentered(Renderer& renderer, int y, const std::string& s, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(s, 0, kScreenWidth), y}, s, color);
}

DaySelectScene::DaySelectScene(GameContext& context)
    : m_context(context)
{
    const WorkLog& log = m_context.workLog;
    for (int day = 1; day <= m_context.dayCount(); ++day)
    {
        if (isOpen(day))
        {
            m_items.push_back(Item{day});
        }
    }
    m_items.push_back(Item{0});   // 퇴근하기

    // 처음 커서는 "아직 클리어하지 않은 열린 날" (없으면 마지막으로 연 날)
    m_cursor = static_cast<int>(m_items.size()) - 2;
    for (int i = 0; i + 1 < static_cast<int>(m_items.size()); ++i)
    {
        if (!log.day(m_items[i].day).cleared)
        {
            m_cursor = i;
            break;
        }
    }
}

SceneResult DaySelectScene::update(InputHandler& input)
{
    const int count = static_cast<int>(m_items.size());
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_cursor = (m_cursor + count - 1) % count;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Down:
            m_cursor = (m_cursor + 1) % count;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Confirm:
        {
            m_context.sound.play(Sfx::Select);
            const Item& item = m_items[m_cursor];
            if (item.day == 0)
            {
                return SceneResult::LeaveWork;
            }
            m_context.selectedDay = item.day;
            return SceneResult::Finished;
        }
        case Command::Cancel:
            return SceneResult::Back;   // 타이틀로 (기록은 남는다)
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void DaySelectScene::render(Renderer& renderer) const
{
    const WorkLog& log = m_context.workLog;
    drawCentered(renderer, 1, "그린조아물류 한빛허브 야간조", Color::Yellow);
    drawCentered(renderer, 3, "근무일 선택", Color::White);

    // 모든 날을 보여주되, 잠긴 날은 이름을 가리고 고를 수 없게 한다
    for (int day = 1; day <= m_context.dayCount(); ++day)
    {
        const int y = kListTop + (day - 1) * kRowGap;
        const Stage& stage = m_context.stage(day);
        const bool selected = m_items[m_cursor].day == day;
        const std::string cursor = selected ? "> " : "  ";

        if (!isOpen(day))
        {
            renderer.drawText(Point{kListX, y}, cursor + TextUtil::padRight(std::to_string(day) + "일차 · ???", 24) + "잠김", Color::DarkGray);
            continue;
        }

        const DayRecord& rec = log.day(day);
        std::string status = "새 근무";
        Color color = Color::Gray;
        const std::string best = TextUtil::formatNumber(WorkLog::wage(rec, stage.baseWage())) + "원";
        if (rec.cleared)
        {
            status = "완료   최고 일당 " + best;
            color = Color::Green;
        }
        else if (rec.played)
        {
            status = "실패   최고 일당 " + best;
            color = Color::Red;
        }
        renderer.drawText(Point{kListX, y}, cursor + TextUtil::padRight(stage.title(), 24), selected ? Color::Yellow : Color::White);
        renderer.drawText(Point{kListX + 26, y}, status, color);
    }

    const int leaveY = kListTop + m_context.dayCount() * kRowGap + 1;
    const bool leaveSelected = m_items[m_cursor].day == 0;
    renderer.drawText(Point{kListX, leaveY}, std::string(leaveSelected ? "> " : "  ") + "퇴근하기 (일당 정산)",
                      leaveSelected ? Color::Yellow : Color::Gray);

    // 고른 날의 정보
    const int day = m_items[m_cursor].day;
    if (day > 0)
    {
        const Stage& stage = m_context.stage(day);
        drawCentered(renderer, 18, "목표 " + stage.clearCondition().describe() + "   ·   기본급 " + TextUtil::formatNumber(stage.baseWage()) + "원",
                     Color::Gray);
        if (log.day(day).cleared)
        {
            drawCentered(renderer, 19, "클리어한 날은 다시 해서 기록을 올릴 수 있다.", Color::DarkGray);
        }
    }
    else
    {
        drawCentered(renderer, 18, "지금까지 일한 날로 일당을 정산하고 퇴근한다.", Color::Gray);
    }

    if (m_context.isDemoMode)
    {
        drawCentered(renderer, 21, "[시연 모드] 모든 근무일이 열려 있습니다", Color::Violet);
    }
    drawCentered(renderer, 23, "↑↓ 선택    Enter 확인    Esc 타이틀로", Color::DarkGray);
}

bool DaySelectScene::isOpen(int day) const
{
    return m_context.isDemoMode || m_context.workLog.isUnlocked(day);
}
