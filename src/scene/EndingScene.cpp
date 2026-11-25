#include "EndingScene.h"

#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"
#include "../story/Script.h"

static const int kScreenWidth = 80;

static void drawCentered(Renderer& renderer, int y, const std::string& s, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(s, 0, kScreenWidth), y}, s, color);
}

static std::string endingLetter(Ending ending)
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

std::vector<std::string> EndingScene::nextTimeHints() const
{
    const WorkLog& log = m_context.workLog;
    std::vector<std::string> hints;

    if (m_ending == Ending::C)
    {
        // 다 못 끝냈다: 막힌 날(처음으로 클리어하지 못한 날)의 공략을 보여준다
        for (int day = 1; day <= m_context.dayCount(); ++day)
        {
            if (!log.day(day).cleared)
            {
                hints.push_back(m_context.stage(day).title() + " 공략");
                for (const std::string& hint : Script::hintsForDay(day))
                {
                    hints.push_back("  " + hint);
                }
                return hints;
            }
        }
    }

    if (m_ending == Ending::B)
    {
        // 다 끝냈지만 엔딩 A에는 못 미쳤다: 무엇이 모자랐는지 알려 준다
        hints.push_back("엔딩 A 조건: 수당 합계 " + TextUtil::formatNumber(WorkLog::kEndingAPay) + "원 이상, 파손 "
                        + std::to_string(WorkLog::kEndingAMaxBreaks) + "회 이하");
        if (log.totalPay() < WorkLog::kEndingAPay)
        {
            hints.push_back("  수당 " + TextUtil::formatNumber(WorkLog::kEndingAPay - log.totalPay())
                            + "원 부족. 여러 단을 한 번에, 빨리 출고하자.");
        }
        if (log.totalBreaks() > WorkLog::kEndingAMaxBreaks)
        {
            hints.push_back("  파손 " + std::to_string(log.totalBreaks() - WorkLog::kEndingAMaxBreaks)
                            + "회 초과. ▣▩는 ↓로 놓고 ▤는 빨리 출고하자.");
        }
        return hints;
    }

    hints.push_back("최고의 엔딩! 이제 랭킹 1위를 노려 보자.");
    return hints;
}

void EndingScene::render(Renderer& renderer) const
{
    const WorkLog& log = m_context.workLog;
    const Color accent = m_ending == Ending::C ? Color::Gray : Color::Yellow;

    renderer.drawFrame(Point{8, 3}, 64, 15, accent);
    drawCentered(renderer, 5, endingLetter(m_ending), Color::White);
    drawCentered(renderer, 7, Script::endingTitle(m_ending), accent);
    drawCentered(renderer, 9, "일당 합계 " + TextUtil::formatNumber(m_context.totalWage()) + "원  ·  수당 "
                 + TextUtil::formatNumber(log.totalPay()) + "원  ·  파손 " + std::to_string(log.totalBreaks()) + "회",
                 Color::Gray);

    renderer.drawText(Point{12, 11}, "[다음엔 이렇게]", Color::Green);
    int y = 12;
    for (const std::string& hint : nextTimeHints())
    {
        renderer.drawText(Point{12, y}, hint, Color::White);
        ++y;
    }

    drawCentered(renderer, 20, "플레이해 주셔서 감사합니다.", Color::Gray);
    drawCentered(renderer, 22, "Enter 타이틀로", Color::DarkGray);
}
