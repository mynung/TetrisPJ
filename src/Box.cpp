#include "Box.h"

const int Box::SHAPES[7][4][4][4] = {
    // 0: I (막대)
    {
        {{1,0,0,0},{1,0,0,0},{1,0,0,0},{1,0,0,0}},
        {{1,1,1,1},{0,0,0,0},{0,0,0,0},{0,0,0,0}},
        {{1,0,0,0},{1,0,0,0},{1,0,0,0},{1,0,0,0}},
        {{1,1,1,1},{0,0,0,0},{0,0,0,0},{0,0,0,0}}
    },
    // 1: O (네모)
    {
        {{1,1,0,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
        {{1,1,0,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
        {{1,1,0,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
        {{1,1,0,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}}
    },
    // 2: T ('ㅓ')
    {
        {{0,1,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}},
        {{1,1,1,0},{0,1,0,0},{0,0,0,0},{0,0,0,0}},
        {{1,0,0,0},{1,1,0,0},{1,0,0,0},{0,0,0,0}},
        {{0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}}
    },
    // 3: J ('ㄱ')
    {
        {{1,1,0,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}},
        {{1,1,1,0},{1,0,0,0},{0,0,0,0},{0,0,0,0}},
        {{1,0,0,0},{1,0,0,0},{1,1,0,0},{0,0,0,0}},
        {{0,0,1,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}}
    },
    // 4: L ('ㄴ')
    {
        {{1,1,0,0},{1,0,0,0},{1,0,0,0},{0,0,0,0}},
        {{1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
        {{0,1,0,0},{0,1,0,0},{1,1,0,0},{0,0,0,0}},
        {{1,1,1,0},{0,0,1,0},{0,0,0,0},{0,0,0,0}}
    },
    // 5: Z
    {
        {{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
        {{0,1,0,0},{1,1,0,0},{1,0,0,0},{0,0,0,0}},
        {{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
        {{0,1,0,0},{1,1,0,0},{1,0,0,0},{0,0,0,0}}
    },
    // 6: S
    {
        {{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
        {{1,0,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}},
        {{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
        {{1,0,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}}
    }
};

Box::Box(int shape, BoxColor color, CellType type, int startX, int startY)
    : shape_(shape), angle_(0), x_(startX), y_(startY), color_(color), cellType_(type) {}

int Box::getCell(int row, int col, int customAngle) const {
    int a = (customAngle == -1) ? angle_ : customAngle;
    return SHAPES[shape_][a][row][col];
}

void Box::moveBy(int dx, int dy) {
    x_ += dx;
    y_ += dy;
}

void Box::setPosition(int x, int y) {
    x_ = x;
    y_ = y;
}

NormalBox::NormalBox(int shape, BoxColor color, int startX, int startY)
    : Box(shape, color, CellType::NORMAL, startX, startY) {}

FragileBox::FragileBox(int shape, int startX, int startY)
    : Box(shape, BoxColor::DARK_RED, CellType::FRAGILE, startX, startY) {}

bool FragileBox::onLand(int dropDistance, bool isHardDrop) {
    if (isHardDrop && dropDistance >= 2) {
        broken_ = true;
        color_ = BoxColor::DARK_GRAY;
        cellType_ = CellType::BROKEN;
        return true;
    }
    return false;
}

FrozenBox::FrozenBox(int shape, int startX, int startY)
    : Box(shape, BoxColor::DARK_SKY_BLUE, CellType::FROZEN, startX, startY) {}