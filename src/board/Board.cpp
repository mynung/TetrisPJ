#include "Board.h"

#include <algorithm>
#include <stdexcept>

void Board::reset()
{
    for (Row& row : m_rows)
    {
        row.fill(Cell{});
    }
}

const Cell& Board::at(Point pos) const
{
    if (!isInside(pos))
    {
        throw std::out_of_range("Board::at: 게임판 밖 좌표");
    }
    return m_rows[static_cast<std::size_t>(pos.y)][static_cast<std::size_t>(pos.x)];
}

bool Board::isFree(Point pos) const
{
    if (pos.x < 0 || pos.x >= kWidth || pos.y >= kHeight)
    {
        return false;   // 좌우 벽, 바닥
    }
    if (pos.y < 0)
    {
        return true;    // 게임판 위쪽: 막 나온 박스가 지나가는 빈 공간
    }
    return at(pos).isEmpty();
}

bool Board::canPlace(const std::vector<Point>& cells) const
{
    return std::all_of(cells.begin(), cells.end(), [this](Point p) { return isFree(p); });
}

bool Board::lock(const std::vector<Point>& cells, Cell cell)
{
    if (!canPlace(cells))
    {
        throw std::invalid_argument("Board::lock: 들어갈 수 없는 자리에 고정하려 함");
    }
    const bool sticksOut = std::any_of(cells.begin(), cells.end(), [](Point p) { return p.y < 0; });
    if (sticksOut)
    {
        return false;   // 적재 실패: 짐칸 천장 위까지 쌓임
    }

    for (Point p : cells)
    {
        m_rows[static_cast<std::size_t>(p.y)][static_cast<std::size_t>(p.x)] = cell;
    }
    return true;
}

std::vector<int> Board::findFullRows() const
{
    std::vector<int> full;
    for (int y = 0; y < kHeight; ++y)
    {
        const Row& row = m_rows[static_cast<std::size_t>(y)];
        const bool isFull = std::none_of(row.begin(), row.end(), [](const Cell& c) { return c.isEmpty(); });
        if (isFull)
        {
            full.push_back(y);
        }
    }
    return full;
}

std::vector<Board::Row> Board::clearRows(const std::vector<int>& rows)
{
    std::array<bool, kHeight> remove{};
    std::vector<Row> removed;
    for (int y : rows)
    {
        if (y < 0 || y >= kHeight)
        {
            throw std::out_of_range("Board::clearRows: 없는 줄 번호");
        }
        if (!remove[static_cast<std::size_t>(y)])
        {
            remove[static_cast<std::size_t>(y)] = true;
            removed.push_back(m_rows[static_cast<std::size_t>(y)]);
        }
    }

    // 아래에서부터 남길 줄만 차곡차곡 내려 담는다.
    // (원본처럼 한 줄 지울 때마다 위를 한 칸씩 당기면, 여러 줄일 때 순서에 따라 줄을 건너뛸 수 있다)
    int write = kHeight - 1;
    for (int read = kHeight - 1; read >= 0; --read)
    {
        if (!remove[static_cast<std::size_t>(read)])
        {
            m_rows[static_cast<std::size_t>(write)] = m_rows[static_cast<std::size_t>(read)];
            --write;
        }
    }
    for (; write >= 0; --write)
    {
        m_rows[static_cast<std::size_t>(write)].fill(Cell{});
    }
    return removed;
}

int Board::topFilledRow() const
{
    for (int y = 0; y < kHeight; ++y)
    {
        const Row& row = m_rows[static_cast<std::size_t>(y)];
        if (std::any_of(row.begin(), row.end(), [](const Cell& c) { return !c.isEmpty(); }))
        {
            return y;
        }
    }
    return kHeight;
}

bool Board::isInside(Point pos)
{
    return pos.x >= 0 && pos.x < kWidth && pos.y >= 0 && pos.y < kHeight;
}
