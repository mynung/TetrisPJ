#include "ScoreKeeper.h"

#include <algorithm>

LineClearScore ScoreKeeper::scoreLines(const std::vector<Board::Row>& rows, int multiplier)
{
    LineClearScore result;
    result.lines = static_cast<int>(rows.size());

    const std::size_t index = std::min(rows.size(), kLineScores.size() - 1);
    result.base = kLineScores[index] * multiplier;

    for (const Board::Row& row : rows)
    {
        int frozenInRow = 0;
        for (const Cell& cell : row)
        {
            if (cell.kind == CellKind::Fragile)
            {
                ++result.safeCells;
            }
            else if (cell.kind == CellKind::Frozen)
            {
                ++frozenInRow;
            }
        }
        // 여러 줄을 동시에 지우면 줄마다 따로 판정한다
        if (frozenInRow >= kFrozenBundleMinCells)
        {
            ++result.frozenBundles;
        }
    }
    result.safeBonus = result.safeCells * kSafeLoadPerCell;
    result.frozenBonus = result.frozenBundles * kFrozenBundleBonus;

    m_score += result.total();
    return result;
}

int ScoreKeeper::applyBreak(int multiplier)
{
    ++m_breaks;
    const int penalty = std::min(m_score, kBreakPenalty * multiplier);
    m_score -= penalty;
    return penalty;
}

void ScoreKeeper::addBonus(int points)
{
    m_score = std::max(0, m_score + points);
}
