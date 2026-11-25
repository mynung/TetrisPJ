#include "RankingScene.h"

#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

static const int kScreenWidth = 80;
static const int kTableX = 18;
static const int kHeaderY = 5;
static const int kFirstRowY = 7;
static const int kBlinkHalfMs = 400;

static void drawCentered(Renderer& renderer, int y, const std::string& text, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(text, 0, kScreenWidth), y}, text, color);
}

static std::string rankRow(const std::string& rank, const std::string& name, const std::string& wage, const std::string& ending)
{
    return TextUtil::padLeft(rank, 4) + "   " + TextUtil::padRight(name, 12) + TextUtil::padLeft(wage, 16) + "   "
        + TextUtil::padRight(ending, 6);
}

RankingScene::RankingScene(GameContext& context)
    : m_context(context)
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
            m_context.sound.play(Sfx::Select);
            return SceneResult::Finished;
        }
    }
    return SceneResult::Ongoing;
}

void RankingScene::render(Renderer& renderer) const
{
    const Ranking& ranking = m_context.ranking;
    drawCentered(renderer, 2, "==================== 일당 랭킹 ====================", Color::Yellow);
    renderer.drawText(Point{kTableX, kHeaderY}, rankRow("순위", "이름", "일당 합계", "엔딩"), Color::Gray);

    const std::vector<RankEntry>& entries = ranking.entries();
    if (entries.empty())
    {
        drawCentered(renderer, kFirstRowY + 2, "아직 기록이 없습니다. 첫 번째 주인공이 되어 보세요!", Color::DarkGray);
    }
    for (int i = 0; i < static_cast<int>(entries.size()); ++i)
    {
        const RankEntry& entry = entries[i];
        const std::string ending(1, Ranking::endingLetter(entry.ending));
        const std::string row = rankRow(std::to_string(i + 1), entry.name, TextUtil::formatNumber(entry.wage) + "원", ending);

        // 방금 등록한 기록은 깜빡이며 강조한다
        Color color = i < 3 ? Color::White : Color::Gray;
        if (i == m_context.lastRank)
        {
            color = (m_blinkMs / kBlinkHalfMs) % 2 == 0 ? Color::Yellow : Color::White;
            renderer.drawText(Point{kTableX - 4, kFirstRowY + i}, "▶", Color::Yellow);
        }
        renderer.drawText(Point{kTableX, kFirstRowY + i}, row, color);
    }

    if (ranking.hasSaveError())
    {
        drawCentered(renderer, 19, "랭킹 파일을 저장하지 못했습니다. (이번 실행 동안만 보입니다)", Color::Red);
    }
    drawCentered(renderer, 23, "Enter 계속", Color::DarkGray);
}
