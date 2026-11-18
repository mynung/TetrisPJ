#pragma once
#include <string>
#include <string_view>   // C++17 std::string_view (설명은 아래 drawText 주석)

#include "../common/GameTypes.h"   // Color, Point: 팀 공통 타입

// 화면 출력의 추상 클래스.
// 장면(Scene)은 이 클래스만 알고, 글자가 실제로 어디에 어떻게 찍히는지(콘솔 API)는 모른다.
//
// 자식 클래스가 반드시 만들어야 하는 함수는 순수 가상 함수 clear, drawText, present 세 개다.
// fillRect, drawFrame, drawCell은 이 세 함수만 불러서 부모(Renderer)에서 한 번만 구현해 둔다.
// → 출력 방식을 바꾸거나 테스트용 가짜 출력을 만들 때 세 함수만 새로 만들면 된다.
//
// 좌표는 화면 좌표: x = 열(0~79, 오른쪽으로 증가), y = 행(0~24, 아래로 증가).
// 글자 폭: ASCII 글자는 1열, 한글·■·┏ 같은 그 밖의 글자는 2열을 차지한다.
class Renderer
{
public:
    // constexpr: 컴파일할 때 값이 정해지는 상수 (02-p36)
    static constexpr int kScreenWidth = 80;    // 화면 열 수
    static constexpr int kScreenHeight = 25;   // 화면 행 수
    static constexpr int kCellWidth = 2;       // 격자(게임판 등) 한 칸 = 화면 2열

    // 부모 포인터(unique_ptr<Renderer>)로 자식 객체를 지울 때 자식 소멸자까지 불리도록 가상 소멸자로 둔다
    virtual ~Renderer() = default;

    // ---- 순수 가상 함수: 자식 클래스가 반드시 구현한다 ----

    // 화면 전체를 빈칸으로 만든다. 장면을 바꿀 때 Game이 부른다.
    virtual void clear() = 0;

    // pos부터 오른쪽으로 text 한 줄을 쓴다. 화면 밖으로 나가는 글자와 줄바꿈 같은 제어 문자는 버린다.
    // text는 std::string_view(C++17, 수업 외 문법): 문자열을 복사하지 않고 '보기만' 하는 타입이라
    // 문자열 리터럴("..."), std::string, string_view를 모두 그대로 받을 수 있다(C의 TitleScene은 string_view로 넘긴다).
    // 원래 문자열이 사라진 뒤에는 쓸 수 없으므로, 오래 저장할 때는 std::string으로 복사한다(ScreenBuffer가 그렇게 한다).
    virtual void drawText(Point pos, std::string_view text, Color color) = 0;

    // 지금까지 그린 내용을 실제 화면에 반영한다. Game이 매 프레임 render 다음에 한 번 부른다.
    virtual void present() = 0;

    // ---- 공용 그리기: 위 세 함수만으로 구현되어 있어 모든 자식이 그대로 물려받는다 ----

    // pos부터 width열 × height행을 빈칸으로 만든다. (영역 지우기)
    void fillRect(Point pos, int width, int height);

    // pos부터 width열 × height행 크기의 ┏━┓ 테두리를 그린다. 안쪽은 건드리지 않는다.
    // 테두리 글자가 2열이라 width는 짝수로 내림하고, 4열 × 2행보다 작으면 그리지 않는다.
    void drawFrame(Point pos, int width, int height, Color color);

    // 격자 좌표 cell(열, 행) 칸에 glyph(■ 같은 2열 글자)를 그린다.
    // origin = 격자 (0, 0) 칸의 화면 위치. 칸 하나는 화면 kCellWidth열을 차지한다.
    // 격자 왼쪽·위쪽 밖(음수 좌표) 칸은 그리지 않는다. (막 나와서 일부가 게임판 위에 걸친 박스 등)
    void drawCell(Point origin, Point cell, std::string_view glyph, Color color);
};
