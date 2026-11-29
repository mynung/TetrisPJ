#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Shape.h"
#include "../board/Cell.h"

// 박스가 바닥에 닿을 때 생긴 사건. PlayScene이 받아서 감점·알림·소리로 처리한다.
enum class LandingEvent
{
    None,
    Broken,   // 파손주의 박스가 깨짐
    Crush     // 중량 박스가 세게 떨어져 주변 박스를 누름
};

// 떨어지고 있는 택배 박스 하나 (원본의 block_shape + block_angle).
// 위치는 PlayScene이 들고, 박스는 모양·회전 상태·종류별 규칙만 안다.
// 종류(일반·파손주의·냉동·중량)마다 다른 부분은 가상 함수로 둔다.
// 새 종류 = Box를 상속한 클래스 하나 + 스테이지 데이터(Stage.cpp)에 견본 한 줄. 다른 파일은 고치지 않는다.
class Box
{
public:
    explicit Box(ShapeType shape);

    // unique_ptr<Box>로 자식 박스를 지울 때 자식 소멸자까지 불리도록
    virtual ~Box() = default;

    // 부모 타입으로 복사하면 자식 클래스의 멤버가 빠진 채 복사되므로 막는다. 새 박스는 clone으로 만든다
    Box(const Box&) = delete;
    Box& operator=(const Box&) = delete;

    ShapeType shape() const { return m_shape; }
    int rotation() const { return m_rotation; }
    void setRotation(int rotation);   // 0~3이 아니면 std::out_of_range

    // origin(4×4 틀의 왼쪽 위)에 놓았을 때 차지하는 게임판 칸들. 현재 회전 상태 기준
    std::vector<Point> cellsAt(Point origin) const;
    // 같은 계산을 다른 회전 상태로 (회전해 볼 때 미리 검사하는 용도)
    std::vector<Point> cellsAt(Point origin, int rotation) const;

    // ---- 박스 종류마다 다른 부분 ----

    // 이 박스와 같은 종류·같은 설정의 새 박스를 shape 모양으로 만든다 (견본 복제).
    // BoxFactory는 스테이지가 준 견본 중 하나를 고른 뒤 이 함수만 부른다 → 어떤 박스 클래스가 있는지 몰라도 된다
    virtual std::unique_ptr<Box> clone(ShapeType shape) const = 0;

    // 화면에 보여 줄 종류 이름 ("일반", "파손주의", "냉동", "중량")
    virtual std::string kindName() const = 0;

    // 근무 안내·게임 설명에 보여 줄 한 줄 규칙 ("Space로 2칸 이상 떨어뜨리면 깨진다 ...")
    virtual std::string description() const = 0;

    // 이 박스의 칸 (종류 + 색 + 글자). 고정할 때 이 값이 게임판에 남는다
    virtual Cell cell() const = 0;

    // 하드드롭(Space)으로 distance칸을 한 번에 떨어진 직후 불린다.
    // 기본은 아무 일도 없다. 파손주의·중량 박스만 다시 정의한다.
    virtual LandingEvent onHardDrop(int distance);

    // 돌릴 수 있는 박스인가. 기본은 true, 중량 박스만 false
    virtual bool canRotate() const;

private:
    ShapeType m_shape;
    int m_rotation = 0;
};
