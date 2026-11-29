#include "Board.h"

#include <algorithm>   // all_of [14주]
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
    return m_rows[pos.y][pos.x];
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
    for (const Point& p : cells)
    {
        if (!isFree(p))
        {
            return false;
        }
    }
    return true;
}

bool Board::lock(const std::vector<Point>& cells, Cell cell)
{
    if (!canPlace(cells))
    {
        throw std::invalid_argument("Board::lock: 들어갈 수 없는 자리에 고정하려 함");
    }
    for (const Point& p : cells)
    {
        if (p.y < 0)
        {
            return false;   // 적재 실패: 짐칸 천장 위까지 쌓임
        }
    }

    for (Point p : cells)
    {
        m_rows[p.y][p.x] = cell;
    }
    return true;
}

std::vector<int> Board::findFullRows() const
{
    std::vector<int> full;
    for (int y = 0; y < kHeight; ++y)
    {
        if (isRowFull(y))
        {
            full.push_back(y);
        }
    }
    return full;
}

std::vector<Board::Row> Board::clearRows(const std::vector<int>& rows)
{
    std::array<bool, kHeight> remove{};   // 지울 줄이면 true [12주]
    std::vector<Row> removed;
    for (int y : rows)
    {
        if (y < 0 || y >= kHeight)
        {
            throw std::out_of_range("Board::clearRows: 없는 줄 번호");
        }
        if (!remove[y])
        {
            remove[y] = true;
            removed.push_back(m_rows[y]);
        }
    }

    // 아래에서부터 남길 줄만 차곡차곡 내려 담는다.
    // (원본처럼 한 줄 지울 때마다 위를 한 칸씩 당기면, 여러 줄일 때 순서에 따라 줄을 건너뛸 수 있다)
    int write = kHeight - 1;
    for (int read = kHeight - 1; read >= 0; --read)
    {
        if (!remove[read])
        {
            m_rows[write] = m_rows[read];
            --write;
        }
    }
    for (; write >= 0; --write)
    {
        m_rows[write].fill(Cell{});
    }
    return removed;
}

int Board::topFilledRow() const
{
    for (int y = 0; y < kHeight; ++y)
    {
        for (const Cell& cell : m_rows[y])
        {
            if (!cell.isEmpty())
            {
                return y;
            }
        }
    }
    return kHeight;
}

int Board::updateThaw(int dtMs)
{
    int thawed = 0;
    for (Row& row : m_rows)
    {
        for (Cell& cell : row)
        {
            if (cell.kind != CellKind::Frozen || cell.thawLeftMs <= 0)
            {
                continue;   // 냉동 칸이 아니거나, 녹지 않는 냉동 칸
            }
            cell.thawLeftMs -= dtMs;
            if (cell.thawLeftMs <= 0)
            {
                cell = brokenCell();
                ++thawed;
            }
        }
    }
    return thawed;
}

int Board::crushAround(const std::vector<Point>& cells)
{
    const Point directions[] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}};   // 아래, 왼쪽, 오른쪽, 위
    int crushed = 0;
    for (const Point& p : cells)
    {
        for (const Point& d : directions)
        {
            const Point next = p + d;
            if (!isInside(next))
            {
                continue;
            }
            bool isOwnCell = false;   // 중량 박스 자기 칸은 깨지지 않는다
            for (const Point& own : cells)
            {
                if (own == next)
                {
                    isOwnCell = true;
                }
            }
            Cell& cell = m_rows[next.y][next.x];
            if (isOwnCell || cell.isEmpty() || cell.kind == CellKind::Broken)
            {
                continue;
            }
            cell = brokenCell();
            ++crushed;
        }
    }
    return crushed;
}

bool Board::isRowFull(int y) const
{
    // [13주] 람다: 칸 하나를 받아 차 있으면 true. all_of는 줄의 모든 칸이 true일 때만 true
    return std::all_of(m_rows[y].begin(), m_rows[y].end(), [](const Cell& cell) { return !cell.isEmpty(); });
}

bool Board::isInside(Point pos)
{
    return pos.x >= 0 && pos.x < kWidth && pos.y >= 0 && pos.y < kHeight;
}
