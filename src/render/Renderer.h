#pragma once
#include <string>

#include "../common/GameTypes.h"

// 화면 출력을 맡는 추상 클래스. 자식은 clear, drawText, present만 구현하면 된다
class Renderer
{
public:
    static constexpr int kScreenWidth = 80;    // 화면 열 수
    static constexpr int kScreenHeight = 25;   // 화면 행 수
    static constexpr int kCellWidth = 2;       // 격자 한 칸 = 화면 2열

    // 자식 소멸자까지 불리도록
    virtual ~Renderer() = default;

    // ---- 순수 가상 함수 ----

    // 화면 전체를 빈칸으로
    virtual void clear() = 0;

    // pos부터 text 한 줄을 쓴다 (화면 밖 글자와 제어 문자는 버린다)
    virtual void drawText(Point pos, const std::string& text, Color color) = 0;

    // 그린 내용을 실제 화면에 반영한다 (매 프레임 한 번)
    virtual void present() = 0;

    // 문자열이 이 출력 장치에서 차지하는 열 수 (ConsoleRenderer는 시작할 때 잰 값을 쓴다)
    virtual int glyphColumns(const std::string& text) const;

    // ---- 공용 그리기 (위 함수들로 구현) ----

    // 영역을 빈칸으로
    void fillRect(Point pos, int width, int height);

    // ┏━┓ 테두리를 그린다 (안쪽은 그대로)
    void drawFrame(Point pos, int width, int height, Color color);

    // 격자 한 칸(kCellWidth열)에 glyph 하나를 찍는다. "  "를 주면 칸을 비운다
    void drawBlock(Point pos, const std::string& glyph, Color color);

    // 격자 좌표 cell 칸을 그린다. origin = 격자 (0, 0)의 화면 위치. 음수 좌표는 그리지 않는다
    void drawCell(Point origin, Point cell, const std::string& glyph, Color color);

    // y줄 가운데에 text를 쓴다
    void drawCentered(int y, const std::string& text, Color color);

    // left부터 width열 범위의 가운데에 text를 쓴다
    void drawCentered(int left, int width, int y, const std::string& text, Color color);
};
