#include "SettlementScene.h"

#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

constexpr int kRowIntervalMs = 300;   // 한 줄씩 나타나는 간격
constexpr int kTableX = 6;
constexpr int kHeaderY = 4;
constexpr int kFirstRowY = 6;

// 열 폭 (화면 열 수)
constexpr int kNameWidth = 20;
constexpr int kResultWidth = 6;
constexpr int kLinesWidth = 6;
constexpr int kPayWidth = 10;
constexpr int kBreaksWidth = 6;
constexpr int kRetriesWidth = 7;
constexpr int kWageWidth = 13;

static std::string tableRow(const std::string& name, const std::string& result, const std::string& lines,
                            const std::string& pay, const std::string& breaks, const std::string& retries,
                            const std::string& wage)
{
    return TextUtil::padRight(name, kNameWidth) + TextUtil::padRight(result, kResultWidth)
        + TextUtil::padLeft(lines, kLinesWidth) + TextUtil::padLeft(pay, kPayWidth)
        + TextUtil::padLeft(breaks, kBreaksWidth) + TextUtil::padLeft(retries, kRetriesWidth)
        + TextUtil::padLeft(wage, kWageWidth);
}

SettlementScene::SettlementScene(GameContext& context)
    : m_context(context)
{
    for (int day = 1; day <= m_context.dayCount(); ++day)
    {
        if (m_context.workLog().day(day).played)
        {
            m_days.push_back(day);
        }
    }
}

void SettlementScene::onEnter()
{
    m_timer.reset();
    m_elapsedMs = 0;
}

SceneResult SettlementScene::update(InputHandler& input)
{
    m_elapsedMs += m_timer.tick();

    Command command = input.poll();
    while (command != Command::None)
    {
        if (command == Command::Confirm)
        {
            m_context.sound().play(Sfx::Select);
            if (revealedRows() < totalRows())
            {
                m_isShowingAll = true;   // 아직 다 안 나왔으면 먼저 다 보여 준다
            }
            else
            {
                return SceneResult::Finished;
            }
        }
        command = input.poll();
    }
    return SceneResult::Ongoing;
}

int SettlementScene::totalRows() const
{
    return static_cast<int>(m_days.size()) + 1;   // 근무일 줄들 + 합계 줄
}

int SettlementScene::revealedRows() const
{
    if (m_isShowingAll)
    {
        return totalRows();
    }
    const int byTime = m_elapsedMs / kRowIntervalMs;
    return byTime < totalRows() ? byTime : totalRows();
}

void SettlementScene::render(Renderer& renderer) const
{
    const WorkLog& log = m_context.workLog();

    renderer.drawCentered(2, "======================== 일당 정산서 ========================", Color::Yellow);
    renderer.drawText(Point{kTableX, kHeaderY}, tableRow("근무일", "결과", "출고", "수당", "파손", "재작업", "일당"), Color::Gray);

    const int shown = revealedRows();
    int y = kFirstRowY;
    for (int i = 0; i < static_cast<int>(m_days.size()); ++i)
    {
        const int day = m_days[i];
        const DayRecord& rec = log.day(day);
        const Stage& stage = m_context.stage(day);
        const long long wage = WorkLog::wage(rec, stage.baseWage());
        if (i < shown)
        {
            const std::string name = std::to_string(day) + "일차 " + stage.name();
            const std::string row = tableRow(name, rec.cleared ? "완료" : "실패", std::to_string(rec.lines),
                                             TextUtil::formatNumber(rec.pay), std::to_string(rec.breaks),
                                             std::to_string(rec.retries()), TextUtil::won(wage));
            renderer.drawText(Point{kTableX, y}, row, rec.cleared ? Color::White : Color::Red);
        }
        ++y;
    }
    if (m_days.empty())
    {
        renderer.drawText(Point{kTableX, y}, "근무 기록이 없다.", Color::DarkGray);
        ++y;
    }

    if (shown >= totalRows())
    {
        renderer.drawText(Point{kTableX, y}, std::string(69, '-'), Color::DarkGray);
        const std::string total = tableRow("합계", "", std::to_string(log.totalLines()), TextUtil::formatNumber(log.totalPay()),
                                           std::to_string(log.totalBreaks()), std::to_string(log.totalRetries()),
                                           TextUtil::won(m_context.totalWage()));
        renderer.drawText(Point{kTableX, y + 1}, total, Color::Yellow);
        renderer.drawCentered(19, "일당 = 기본급(실패한 날은 절반) + 출고 수당·보너스 + 조기 완료 - 파손 감점", Color::DarkGray);
        renderer.drawCentered(21, "Enter 계속", Color::Gray);
    }
}
