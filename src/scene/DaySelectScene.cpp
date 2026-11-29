#include "DaySelectScene.h"

#include <algorithm>   // find_if [14주]
#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

constexpr int kListX = 12;
constexpr int kListTop = 6;
constexpr int kRowGap = 2;
constexpr int kLeaveWork = 0;   // m_days에서 [퇴근하기]를 뜻하는 값

static bool isOpenDay(GameContext& context, int day)
{
    return context.isDemoMode() || context.workLog().isUnlocked(day);
}

// 고를 수 있는 항목: 열린 근무일들 + 퇴근하기
static std::vector<int> openDays(GameContext& context)
{
    std::vector<int> days;
    for (int day = 1; day <= context.dayCount(); ++day)
    {
        if (isOpenDay(context, day))
        {
            days.push_back(day);
        }
    }
    days.push_back(kLeaveWork);
    return days;
}

// 처음 커서: 아직 완료하지 않은 첫 열린 날. 4일을 모두 끝냈으면 [퇴근하기]
static int firstCursor(GameContext& context, const std::vector<int>& days)
{
    const WorkLog& log = context.workLog();
    const int leaveIndex = static_cast<int>(days.size()) - 1;
    if (log.allCleared())
    {
        return leaveIndex;   // 다른 날을 다시 해서 기록을 올릴 수도 있다
    }
    // [13주] 람다 [&log]: 바깥 변수 log를 참조로 붙잡아 쓰는 이름 없는 함수
    const auto notCleared = std::find_if(days.begin(), days.end() - 1, [&log](int day) { return !log.day(day).cleared; });
    if (notCleared == days.end() - 1)
    {
        return leaveIndex - 1;   // 열린 날을 다 끝냈다 → 마지막으로 연 날
    }
    return static_cast<int>(notCleared - days.begin());
}

DaySelectScene::DaySelectScene(GameContext& context)
    : m_context(context)
    , m_days(openDays(context))   // m_days가 m_cursor보다 먼저 선언되어 있어 먼저 만들어진다
    , m_cursor(static_cast<int>(m_days.size()), firstCursor(context, m_days))
{
}

int DaySelectScene::cursorDay() const
{
    return m_days[static_cast<std::size_t>(m_cursor.index())];
}

SceneResult DaySelectScene::update(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_cursor.moveUp();
            m_isAskingLeave = false;
            m_context.sound().play(Sfx::Select);
            break;
        case Command::Down:
            m_cursor.moveDown();
            m_isAskingLeave = false;
            m_context.sound().play(Sfx::Select);
            break;
        case Command::Confirm:
            m_context.sound().play(Sfx::Select);
            if (cursorDay() != kLeaveWork)
            {
                m_context.selectDay(cursorDay());
                return SceneResult::Finished;
            }
            // 퇴근은 되돌릴 수 없으니(정산 → 엔딩 → 기록 초기화) 한 번 더 확인한다
            if (!m_isAskingLeave)
            {
                m_isAskingLeave = true;
                break;
            }
            // 하루도 일하지 않았으면 정산·엔딩 없이 타이틀로 돌아간다
            return m_context.workLog().playedDays() > 0 ? SceneResult::LeaveWork : SceneResult::Back;
        case Command::Cancel:
            if (m_isAskingLeave)
            {
                m_isAskingLeave = false;   // 퇴근 확인만 취소한다
                break;
            }
            return SceneResult::Back;   // 타이틀로 (기록은 남는다)
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void DaySelectScene::render(Renderer& renderer) const
{
    const WorkLog& log = m_context.workLog();
    renderer.drawCentered(1, "그린조아물류 한빛허브 야간조", Color::Yellow);
    renderer.drawCentered(3, "근무일 선택", Color::White);

    // 모든 날을 보여 주되, 잠긴 날은 이름을 가리고 고를 수 없게 한다
    for (int day = 1; day <= m_context.dayCount(); ++day)
    {
        const int y = kListTop + (day - 1) * kRowGap;
        const Stage& stage = m_context.stage(day);
        const bool selected = cursorDay() == day;
        const std::string cursor = selected ? "> " : "  ";

        if (!isOpen(day))
        {
            renderer.drawText(Point{kListX, y}, cursor + TextUtil::padRight(std::to_string(day) + "일차 · ???", 24) + "잠김", Color::DarkGray);
            continue;
        }

        const DayRecord& rec = log.day(day);
        std::string status = "새 근무";
        Color color = Color::Gray;
        const std::string best = TextUtil::won(WorkLog::wage(rec, stage.baseWage()));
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
    const bool leaveSelected = cursorDay() == kLeaveWork;
    renderer.drawText(Point{kListX, leaveY}, std::string(leaveSelected ? "> " : "  ") + "퇴근하기 (일당 정산)",
                      leaveSelected ? Color::Yellow : Color::Gray);

    // 고른 날의 정보
    const int day = cursorDay();
    if (day != kLeaveWork)
    {
        const Stage& stage = m_context.stage(day);
        renderer.drawCentered(18, "목표 " + stage.clearCondition().describe() + "   ·   기본급 " + TextUtil::won(stage.baseWage()),
                              Color::Gray);
        if (log.day(day).cleared)
        {
            renderer.drawCentered(19, "완료한 날은 다시 해서 기록을 올릴 수 있다. (대사 없이 바로 시작)", Color::DarkGray);
        }
    }
    else if (m_isAskingLeave)
    {
        const bool hasWorked = log.playedDays() > 0;
        renderer.drawCentered(18, hasWorked ? "정말 퇴근할까? 지금까지 일한 날로 정산하고 엔딩으로 간다."
                                            : "아직 하루도 일하지 않았다. 타이틀로 돌아갈까?",
                              Color::Yellow);
        renderer.drawCentered(19, hasWorked ? "Enter 한 번 더: 퇴근    Esc: 취소" : "Enter 한 번 더: 타이틀로    Esc: 취소", Color::Yellow);
    }
    else if (log.allCleared())
    {
        renderer.drawCentered(18, "4일 모두 완료! 퇴근해서 일당을 정산하자.", Color::Green);
        renderer.drawCentered(19, "다른 날을 다시 해서 기록을 올릴 수도 있다.", Color::DarkGray);
    }
    else
    {
        renderer.drawCentered(18, "지금까지 일한 날로 일당을 정산하고 퇴근한다.", Color::Gray);
    }

    if (m_context.isDemoMode())
    {
        renderer.drawCentered(21, "[시연 모드] 모든 근무일이 열려 있다", Color::Violet);
    }
    renderer.drawCentered(23, "↑↓ 선택    Enter 확인    Esc 타이틀로", Color::DarkGray);
}

bool DaySelectScene::isOpen(int day) const
{
    return isOpenDay(m_context, day);
}
