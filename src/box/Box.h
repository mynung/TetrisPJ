#pragma once
#include <string>
#include <vector>

#include "Shape.h"
#include "../board/Cell.h"

// 박스가 땅에 닿을 때 생긴 사건. PlayScene이 받아서 점수·알림·소리로 처리한다.
enum class LandingEvent
{
    None,
    Broken,   // 파손주의 박스가 깨짐
    Crush     // 중량 박스가 세게 떨어져 주변 박스를 누름
};

// 떨어지고 있는 택배 박스 하나 (원본의 block_shape + block_angle).
// 위치는 PlayScene이 들고, 박스는 "모양·회전 상태·종류별 규칙"만 안다.
//
// 종류(일반·파손주의·냉동·중량)마다 다른 것은 가상 함수로 둔다.
// 원본은 색을 switch(shape)로 정해서 종류를 늘리려면 여러 곳을 고쳐야 했다.
// 여기서는 새 종류를 만들 때 Box를 상속한 클래스 하나와 BoxFactory에 한 줄만 추가하면 된다.
class Box
{
public:
    explicit Box(ShapeType shape);

    // unique_ptr<Box>로 자식 박스를 지울 때 자식 소멸자까지 불리도록
    virtual ~Box() = default;

    // 부모 타입으로 복사하면 자식 부분이 잘려 나가므로(슬라이싱) 복사를 막는다
    Box(const Box&) = delete;
    Box& operator=(const Box&) = delete;

    ShapeType shape() const { return m_shape; }
    int rotation() const { return m_rotation; }
    void setRotation(int rotation);   // 0~3이 아니면 std::out_of_range

    // origin(4×4 틀의 왼쪽 위)에 놓았을 때 차지하는 게임판 칸들. 현재 회전 상태 기준
    std::vector<Point> cellsAt(Point origin) const;
    // 같은 계산을 다른 회전 상태로 (회전해 볼 때 미리 검사하는 용도)
    std::vector<Point> cellsAt(Point origin, int rotation) const;

    // ---- 박스 종류마다 다른 부분 (다형성) ----

    // 화면에 보여줄 종류 이름 ("일반", "파손주의", "냉동", "중량")
    virtual std::string kindName() const = 0;

    // 근무 설명 화면에 보여줄 한 줄 규칙 ("Space로 2칸 이상 떨어뜨리면 깨진다")
    virtual std::string description() const = 0;

    // 이 박스의 칸이 게임판·화면에서 어떻게 보이는가 (글자 종류 + 색). 고정할 때도 이 값이 남는다.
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
