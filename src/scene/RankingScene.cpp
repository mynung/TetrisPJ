#include "RankingScene.h"

#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

constexpr int kTableX = 18;
constexpr int kHeaderY = 5;
constexpr int kFirstRowY = 7;
constexpr int kBlinkHalfMs = 400;

static std::string rankRow(const std::string& rank, const std::string& name, const std::string& wage, const std::string& ending)
{
    return TextUtil::padLeft(rank, 4) + "   " + TextUtil::padRight(name, 12) + TextUtil::padLeft(wage, 16) + "   "
        + TextUtil::padRight(ending, 6);
}

RankingScene::RankingScene(GameContext& context, bool isAfterEntry)
    : m_context(context)
    , m_isAfterEntry(isAfterEntry)
{
}

void RankingScene::onEnter()
{
    m_timer.reset();
}

SceneResult RankingScene::update(InputHandler& input)
{
    m_blinkMs += m_timer.tick();

    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Confirm || command == Command::Cancel)
        {
            m_context.sound().play(Sfx::Select);
            return SceneResult::Finished;
        }
    }
    return SceneResult::Ongoing;
}

void RankingScene::render(Renderer& renderer) const
{
    const Ranking& ranking = m_context.ranking();
    renderer.drawCentered(2, "==================== 일당 랭킹 ====================", Color::Yellow);
    renderer.drawText(Point{kTableX, kHeaderY}, rankRow("순위", "이름", "일당 합계", "엔딩"), Color::Gray);

    const std::vector<RankEntry>& entries = ranking.entries();
    if (entries.empty())
    {
        renderer.drawCentered(kFirstRowY + 2, "아직 기록이 없다. 4일 근무를 마치고 이름을 남겨 보자.", Color::DarkGray);
    }
    const int highlighted = m_isAfterEntry ? m_context.lastRank() : -1;
    for (int i = 0; i < static_cast<int>(entries.size()); ++i)
    {
        const RankEntry& entry = entries[static_cast<std::size_t>(i)];
        const std::string ending(1, Ranking::endingLetter(entry.ending));
        const std::string row = rankRow(std::to_string(i + 1), entry.name, TextUtil::won(entry.wage), ending);

        // 방금 등록한 기록은 깜빡이며 강조한다
        Color color = i < 3 ? Color::White : Color::Gray;
        if (i == highlighted)
        {
            color = (m_blinkMs / kBlinkHalfMs) % 2 == 0 ? Color::Yellow : Color::White;
            renderer.drawText(Point{kTableX - 4, kFirstRowY + i}, "▶", Color::Yellow);
        }
        renderer.drawText(Point{kTableX, kFirstRowY + i}, row, color);
    }

    if (m_isAfterEntry && highlighted < 0)
    {
        renderer.drawCentered(18, "이번 일당 " + TextUtil::won(m_context.totalWage()) + "은 10위 안에 들지 못했다. 다음 근무 때 다시!",
                              Color::Gray);
    }
    if (ranking.hasSaveError())
    {
        renderer.drawCentered(19, "랭킹 파일을 저장하지 못했다. (게임을 끄면 사라진다)", Color::Red);
    }
    renderer.drawCentered(23, "Enter 계속", Color::DarkGray);
}
