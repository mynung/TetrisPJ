#include "SettlementScene.h"

#include <string>
#include <string_view>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

namespace
{
    using std::chrono::milliseconds;

    constexpr milliseconds kRowInterval{300};   // 한 줄씩 0.3초 간격
    constexpr int kScreenWidth = 80;
    constexpr int kTableX = 6;
    constexpr int kHeaderY = 4;
    constexpr int kFirstRowY = 6;

    // 열 폭 (화면 열 수)
    constexpr int kNameWidth = 20;
    constexpr int kResultWidth = 6;
    constexpr int kLinesWidth = 6;
    constexpr int kScoreWidth = 9;
    constexpr int kBreaksWidth = 6;
    constexpr int kRetriesWidth = 7;
    constexpr int kWageWidth = 13;

    std::string tableRow(std::string_view name, std::string_view result, const std::string& lines, const std::string& score,
                         const std::string& breaks, const std::string& retries, const std::string& wage)
    {
        return text::padRight(name, kNameWidth) + text::padRight(result, kResultWidth) + text::padLeft(lines, kLinesWidth)
            + text::padLeft(score, kScoreWidth) + text::padLeft(breaks, kBreaksWidth) + text::padLeft(retries, kRetriesWidth)
            + text::padLeft(wage, kWageWidth);
    }

    void drawCentered(Renderer& renderer, int y, std::string_view s, Color color)
    {
        renderer.drawText(Point{text::centerX(s, 0, kScreenWidth), y}, s, color);
    }
}

SettlementScene::SettlementScene(GameContext& context)
    : m_context(context)
{
    for (int day = 1; day <= m_context.dayCount(); ++day)
    {
        if (m_context.workLog.day(day).played)
        {
            m_days.push_back(day);
        }
    }
}

void SettlementScene::onEnter()
{
    m_timer.reset();
    m_elapsed = milliseconds{0};
}

SceneResult SettlementScene::update(InputHandler& input)
{
    m_elapsed += m_timer.tick();

    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command != Command::Confirm)
        {
            continue;
        }
        m_context.sound.play(Sfx::Select);
        if (revealedRows() < m_days.size() + 1)
        {
            m_showAll = true;   // 아직 다 안 나왔으면 먼저 다 보여준다
            continue;
        }
        return SceneResult::Finished;
    }
    return SceneResult::Ongoing;
}

std::size_t SettlementScene::revealedRows() const
{
    const std::size_t total = m_days.size() + 1;   // 근무일 줄들 + 합계 줄
    if (m_showAll)
    {
        return total;
    }
    const auto byTime = static_cast<std::size_t>(m_elapsed / kRowInterval);
    return byTime < total ? byTime : total;
}

void SettlementScene::render(Renderer& renderer) const
{
    const WorkLog& log = m_context.workLog;

    drawCentered(renderer, 2, "======================== 일당 정산서 ========================", Color::Yellow);
    renderer.drawText(Point{kTableX, kHeaderY}, tableRow("근무일", "결과", "출고", "점수", "파손", "재작업", "일당"), Color::Gray);

    const std::size_t shown = revealedRows();
    long long totalWage = 0;
    int y = kFirstRowY;
    for (std::size_t i = 0; i < m_days.size(); ++i)
    {
        const int day = m_days[i];
        const DayRecord& rec = log.day(day);
        const Stage& stage = m_context.stage(day);
        const long long wage = WorkLog::wage(rec, stage.baseWage());
        totalWage += wage;
        if (i < shown)
        {
            const std::string name = std::to_string(day) + "일차 " + stage.name();
            renderer.drawText(Point{kTableX, y},
                              tableRow(name, rec.cleared ? "완료" : "실패", std::to_string(rec.lines), text::formatNumber(rec.score),
                                       std::to_string(rec.breaks), std::to_string(rec.retries()), text::formatNumber(wage) + "원"),
                              rec.cleared ? Color::White : Color::Red);
        }
        ++y;
    }
    if (m_days.empty())
    {
        renderer.drawText(Point{kTableX, y++}, "근무 기록이 없습니다.", Color::DarkGray);
    }

    if (shown >= m_days.size() + 1)
    {
        renderer.drawText(Point{kTableX, y}, std::string(68, '-'), Color::DarkGray);
        renderer.drawText(Point{kTableX, y + 1},
                          tableRow("합계", "", std::to_string(log.totalLines()), text::formatNumber(log.totalScore()),
                                   std::to_string(log.totalBreaks()), std::to_string(log.totalRetries()),
                                   text::formatNumber(totalWage) + "원"),
                          Color::Yellow);
        drawCentered(renderer, 21, "Enter 계속", Color::Gray);
    }
}
