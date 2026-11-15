#pragma once
#include <string>

enum class BoxColor {
    BLACK = 0, DARK_BLUE = 1, DARK_GREEN = 2, DARK_SKY_BLUE = 3,
    DARK_RED = 4, DARK_VIOLET = 5, DARK_YELLOW = 6, GRAY = 7,
    DARK_GRAY = 8, BLUE = 9, GREEN = 10, SKY_BLUE = 11,
    RED = 12, VIOLET = 13, YELLOW = 14, WHITE = 15
};

enum class CellType {
    EMPTY = 0,
    WALL = 1,
    NORMAL = 2,     // ■
    FRAGILE = 3,    // ▣
    BROKEN = 4,     // ▒
    FROZEN = 5      // ▤
};

class Box {
protected:
    int shape_;
    int angle_;
    int x_;
    int y_;
    BoxColor color_;
    CellType cellType_;

    static const int SHAPES[7][4][4][4];

public:
    Box(int shape, BoxColor color, CellType type, int startX = 5, int startY = -3);
    virtual ~Box() = default;

    int getShape() const { return shape_; }
    int getAngle() const { return angle_; }
    int getX() const { return x_; }
    int getY() const { return y_; }
    BoxColor getColor() const { return color_; }
    CellType getCellType() const { return cellType_; }

    virtual std::string getSymbol() const = 0;
    virtual std::string getTypeName() const = 0;

    int getCell(int row, int col, int customAngle = -1) const;

    void moveBy(int dx, int dy);
    void setPosition(int x, int y);
    void setAngle(int angle) { angle_ = angle % 4; }
    int getNextAngle() const { return (angle_ + 1) % 4; }

    virtual bool onLand(int dropDistance, bool isHardDrop) { return false; }
};

class NormalBox : public Box {
public:
    NormalBox(int shape, BoxColor color, int startX = 5, int startY = -3);
    std::string getSymbol() const override { return "■"; }
    std::string getTypeName() const override { return "일반"; }
};

class FragileBox : public Box {
private:
    bool broken_ = false;

public:
    FragileBox(int shape, int startX = 5, int startY = -3);
    bool isBroken() const { return broken_; }
    bool onLand(int dropDistance, bool isHardDrop) override;
    std::string getSymbol() const override { return broken_ ? "▒" : "▣"; }
    std::string getTypeName() const override { return broken_ ? "파손됨" : "파손주의"; }
};

class FrozenBox : public Box {
public:
    FrozenBox(int shape, int startX = 5, int startY = -3);
    std::string getSymbol() const override { return "▤"; }
    std::string getTypeName() const override { return "냉동"; }
};