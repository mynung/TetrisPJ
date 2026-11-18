// Board.cpp
#include "Board.h"

Board::Board() {
    reset();
}

void Board::reset() {
    for (int i = 0; i < HEIGHT - 1; ++i) {
        for (int j = 0; j < WIDTH; ++j) {
            if (j == 0 || j == WIDTH - 1) {
                grid_[i][j] = {CellType::WALL, BoxColor::DARK_GRAY};
            } else {
                grid_[i][j] = {CellType::EMPTY, BoxColor::BLACK};
            }
        }
    }
    for (int j = 0; j < WIDTH; ++j) {
        grid_[HEIGHT - 1][j] = {CellType::WALL, BoxColor::DARK_GRAY};
    }
}

const BoardCell& Board::getCell(int row, int col) const {
    return grid_[row][col];
}

bool Board::isWall(int row, int col) const {
    return (col == 0 || col == WIDTH - 1 || row == HEIGHT - 1);
}

bool Board::checkCollision(const Box& box, int targetX, int targetY, int targetAngle) const {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (box.getCell(i, j, targetAngle) == 0) continue;

            int boardX = targetX + j;
            int boardY = targetY + i;

            if (boardX <= 0 || boardX >= WIDTH - 1) {
                return true;
            }
            if (boardY < 0) continue;

            if (boardY >= HEIGHT || grid_[boardY][boardX].type != CellType::EMPTY) {
                return true;
            }
        }
    }
    return false;
}

bool Board::checkCollision(const Box& box) const {
    return checkCollision(box, box.getX(), box.getY(), box.getAngle());
}

bool Board::tryRotate(Box& box) {
    int nextAngle = box.getNextAngle();
    int curX = box.getX();
    int curY = box.getY();

    int offsets[5] = {0, -1, 1, -2, 2};
    int limit = (box.getShape() == 0) ? 5 : 3;

    for (int k = 0; k < limit; ++k) {
        int testX = curX + offsets[k];
        if (!checkCollision(box, testX, curY, nextAngle)) {
            box.setPosition(testX, curY);
            box.setAngle(nextAngle);
            return true;
        }
    }
    return false;
}

bool Board::mergeBox(const Box& box) {
    bool overflowTop = false;

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (box.getCell(i, j) == 1) {
                int boardX = box.getX() + j;
                int boardY = box.getY() + i;

                if (boardY < 0) {
                    overflowTop = true;
                    continue;
                }

                if (boardY < HEIGHT - 1 && boardX > 0 && boardX < WIDTH - 1) {
                    grid_[boardY][boardX] = {box.getCellType(), box.getColor()};
                }
            }
        }
    }
    return !overflowTop;
}

LineClearResult Board::clearFullLines() {
    LineClearResult result;

    for (int i = 0; i < HEIGHT - 1; ++i) {
        bool isFull = true;
        for (int j = 1; j < WIDTH - 1; ++j) {
            if (grid_[i][j].type == CellType::EMPTY) {
                isFull = false;
                break;
            }
        }

        if (isFull) {
            result.clearedRows.push_back(i);

            int frozenCountInRow = 0;
            for (int j = 1; j < WIDTH - 1; ++j) {
                if (grid_[i][j].type == CellType::FRAGILE) {
                    result.safeFragileCells++;
                } else if (grid_[i][j].type == CellType::FROZEN) {
                    frozenCountInRow++;
                }
            }
            if (frozenCountInRow >= 4) {
                result.frozenBundleLines++;
            }

            for (int k = i; k > 0; --k) {
                for (int j = 1; j < WIDTH - 1; ++j) {
                    grid_[k][j] = grid_[k - 1][j];
                }
            }
            for (int j = 1; j < WIDTH - 1; ++j) {
                grid_[0][j] = {CellType::EMPTY, BoxColor::BLACK};
            }
        }
    }
    return result;
}