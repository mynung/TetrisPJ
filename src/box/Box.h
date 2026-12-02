#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Shape.h"
#include "../board/Cell.h"

// 박스가 바닥에 닿을 때 생긴 일
enum class LandingEvent
{
    None,
    Broken,   // 파손주의 박스가 깨짐
    Crush     // 중량 박스가 세게 떨어져 주변 박스를 누름
};

// 떨어지고 있는 박스 하나. 종류마다 다른 부분은 가상 함수로 둔다
class Box
{
public:
    explicit Box(ShapeType shape);

    // 자식 소멸자까지 불리도록
    virtual ~Box() = default;

    // 슬라이싱을 막는다. 복사는 clone으로
    Box(const Box&) = delete;
    Box& operator=(const Box&) = delete;

    ShapeType shape() const { return m_shape; }
    int rotation() const { return m_rotation; }
    void setRotation(int rotation);

    // origin에 놓았을 때 차지하는 칸들 (현재 회전 기준)
    std::vector<Point> cellsAt(Point origin) const;
    // 다른 회전 상태일 때의 칸들 (회전 검사용)
    std::vector<Point> cellsAt(Point origin, int rotation) const;

    // ---- 박스 종류마다 다른 부분 ----

    // 같은 종류의 새 박스를 shape 모양으로 만든다 (견본 복제)
    virtual std::unique_ptr<Box> clone(ShapeType shape) const = 0;

    // 종류 이름
    virtual std::string kindName() const = 0;

    // 한 줄 규칙 설명 (근무 안내, 게임 설명용)
    virtual std::string description() const = 0;

    // 이 박스의 칸 (고정할 때 게임판에 남는다)
    virtual Cell cell() const = 0;

    // Space로 distance칸 떨어진 직후. 파손주의, 중량 박스만 다시 정의한다
    virtual LandingEvent onHardDrop(int distance);

    // 돌릴 수 있나 (중량 박스만 false)
    virtual bool canRotate() const;

private:
    ShapeType m_shape;
    int m_rotation = 0;
};
