#include "FailMenuScene.h"

#include <array>
#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"
#include "../story/Script.h"

constexpr Point kFrame = {8, 5};
constexpr int kWidth = 64;
constexpr int kHeight = 13;
constexpr int kOptionGap = 4;   // 선택지 사이 공백
constexpr std::array<const char*, 3> kOptions = {"다시 하기", "근무일 선택", "퇴근하기"};   // [12주] 개수가 타입에 들어 있다

FailMenuScene::FailMenuScene(GameContext& context, int day)
    : m_context(context)
    , m_day(day)
    , m_hints(Script::hintsForDay(day))   // 없는 날짜면 여기서 std::out_of_range
    , m_cursor(static_cast<int>(kOptions.size()))
{
}

SceneResult FailMenuScene::update(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Left:
        case Command::Up:
            m_cursor.moveUp();
            m_isAskingLeave = false;
            m_context.sound().play(Sfx::Select);
            break;
        case Command::Right:
        case Command::Down:
            m_cursor.moveDown();
            m_isAskingLeave = false;
            m_context.sound().play(Sfx::Select);
            break;
        case Command::Confirm:
            m_context.sound().play(Sfx::Select);
            if (m_cursor.index() == 0)
            {
                return SceneResult::Retry;
            }
            if (m_cursor.index() == 1)
            {
                return SceneResult::Back;
            }
            // 퇴근은 되돌릴 수 없으니(정산 → 엔딩) 한 번 더 확인한다
            if (!m_isAskingLeave)
            {
                m_isAskingLeave = true;
                break;
            }
            return SceneResult::LeaveWork;
        case Command::Cancel:
            if (m_isAskingLeave)
            {
                m_isAskingLeave = false;
                break;
            }
            return SceneResult::Back;   // 근무일 선택으로
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void FailMenuScene::render(Renderer& renderer) const
{
    const DayRecord& rec = m_context.workLog().day(m_day);
    const Stage& stage = m_context.stage(m_day);

    renderer.drawFrame(kFrame, kWidth, kHeight, Color::Red);
    renderer.drawCentered(kFrame.x, kWidth, kFrame.y + 1, stage.title(), Color::White);
    renderer.drawCentered(kFrame.x, kWidth, kFrame.y + 2,
                          "오늘 최고 일당 " + TextUtil::won(WorkLog::wage(rec, stage.baseWage())) + " · 재작업 "
                              + std::to_string(rec.retries()) + "회",
                          Color::Gray);

    // 다음 판을 위한 공략 (오 선배의 팁)
    renderer.drawText(Point{kFrame.x + 4, kFrame.y + 4}, "[오 선배의 팁]", Color::Green);
    int y = kFrame.y + 5;
    for (const std::string& hint : m_hints)
    {
        renderer.drawText(Point{kFrame.x + 6, y}, hint, Color::White);
        ++y;
    }

    // 선택지: 고른 것만 노랑. 세 개를 한 줄로 이어 붙인 전체를 창 가운데에 맞춘다
    int total = 0;
    for (std::size_t i = 0; i < kOptions.size(); ++i)
    {
        total += TextUtil::displayWidth(std::string("> ") + kOptions[i]) + (i + 1 < kOptions.size() ? kOptionGap : 0);
    }
    int x = kFrame.x + (kWidth - total) / 2;
    for (int i = 0; i < m_cursor.count(); ++i)
    {
        const bool isSelected = i == m_cursor.index();
        const std::string item = std::string(isSelected ? "> " : "  ") + kOptions[static_cast<std::size_t>(i)];
        renderer.drawText(Point{x, kFrame.y + 9}, item, isSelected ? Color::Yellow : Color::Gray);
        x += TextUtil::displayWidth(item) + kOptionGap;
    }
    if (m_isAskingLeave)
    {
        renderer.drawCentered(kFrame.x, kWidth, kFrame.y + 11, "정말 퇴근할까? 오늘까지 정산한다. Enter 한 번 더", Color::Yellow);
    }
    renderer.drawCentered(kFrame.x, kWidth, kFrame.y + kHeight + 1, "←→ 선택    Enter 확인    Esc 근무일 선택", Color::DarkGray);
}
