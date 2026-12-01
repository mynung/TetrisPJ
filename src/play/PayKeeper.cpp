#include "PayKeeper.h"

LineClearPay PayKeeper::payLines(const std::vector<Board::Row>& rows, int multiplier)
{
    LineClearPay result;
    result.lines = static_cast<int>(rows.size());

    int index = result.lines;
    if (index >= static_cast<int>(kLinePays.size()))
    {
        index = static_cast<int>(kLinePays.size()) - 1;   // 5단 이상은 4단과 같게
    }
    result.base = kLinePays[index] * multiplier;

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

    m_pay += result.total();
    return result;
}

int PayKeeper::applyBreak(int multiplier)
{
    ++m_breaks;
    int penalty = kBreakPenalty * multiplier;
    if (penalty > m_pay)
    {
        penalty = m_pay;   // 0원 아래로 내려가지 않게
    }
    m_pay -= penalty;
    return penalty;
}

void PayKeeper::addBonus(int won)
{
    m_pay += won;
    if (m_pay < 0)
    {
        m_pay = 0;
    }
}
