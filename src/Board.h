// Board.h
#pragma once
#include <vector>
#include "Box.h"

struct BoardCell {
    CellType type = CellType::EMPTY;
    BoxColor color = BoxColor::BLACK;
};

struct LineClearResult {
    std::vector<int> clearedRows;
    int safeFragileCells = 0;
    int frozenBundleLines = 0;
};

class Board {
public:
    static constexpr int HEIGHT = 21;
    static constexpr int WIDTH = 14;

private:
    BoardCell grid_[HEIGHT][WIDTH];

public:
    Board();
    void reset();

    const BoardCell& getCell(int row, int col) const;
    bool isWall(int row, int col) const;

    bool checkCollision(const Box& box, int targetX, int targetY, int targetAngle) const;
    bool checkCollision(const Box& box) const;

    bool tryRotate(Box& box);
    bool mergeBox(const Box& box);
    LineClearResult clearFullLines();
};