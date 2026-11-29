#pragma once
#include <string>

#include "../common/GameTypes.h"   // Color, Point: 팀 공통 타입

// 화면 출력을 맡는 추상 클래스.
// 장면(Scene)은 이 클래스만 알고, 글자가 실제로 어디에 어떻게 찍히는지(콘솔 API)는 모른다.
//
// 자식 클래스가 반드시 만들어야 하는 함수는 순수 가상 함수 clear, drawText, present 세 개다.
// fillRect, drawFrame, drawBlock, drawCell, drawCentered는 이 세 함수만 불러서 부모(Renderer)에서 한 번만 구현해 둔다.
// → 출력 방식을 바꾸거나 테스트용 가짜 출력을 만들 때 세 함수만 새로 만들면 된다.
//
// 좌표는 화면 좌표: x = 열(0~79, 오른쪽으로 증가), y = 행(0~24, 아래로 증가).
// 글자 폭: ASCII 글자는 1열, 한글은 2열. ■·┏ 같은 기호는 콘솔에 따라 1열 또는 2열로 그려진다
// → glyphColumns()가 출력 장치마다 실제 폭을 알려 준다. drawFrame은 그 폭에 맞춰 선을 잇고,
//   drawBlock은 칸마다 기호를 하나만 찍고 남은 열을 빈칸으로 둔다 (칸이 하나하나 떨어져 보인다).
class Renderer
{
public:
    // constexpr: 컴파일할 때 값이 정해지는 상수
    static constexpr int kScreenWidth = 80;    // 화면 열 수
    static constexpr int kScreenHeight = 25;   // 화면 행 수
    static constexpr int kCellWidth = 2;       // 격자(게임판 등) 한 칸 = 화면 2열

    // 부모 포인터(unique_ptr<Renderer>)로 자식 객체를 지울 때 자식 소멸자까지 불리도록 가상 소멸자로 둔다
    virtual ~Renderer() = default;

    // ---- 순수 가상 함수: 자식 클래스가 반드시 구현한다 ----

    // 화면 전체를 빈칸으로 만든다. 장면을 바꿀 때 Game이 부른다.
    virtual void clear() = 0;

    // pos부터 오른쪽으로 text 한 줄을 쓴다. 화면 밖으로 나가는 글자와 줄바꿈 같은 제어 문자는 버린다.
    // text는 const std::string&로 받는다: 문자열 리터럴("...")도 std::string도 그대로 넘길 수 있다.
    // 원래 문자열이 사라진 뒤에는 쓸 수 없으므로, 오래 저장할 때는 std::string으로 복사한다(ScreenBuffer가 그렇게 한다).
    virtual void drawText(Point pos, const std::string& text, Color color) = 0;

    // 지금까지 그린 내용을 실제 화면에 반영한다. Game이 매 프레임 render 다음에 한 번 부른다.
    virtual void present() = 0;

    // 문자열이 이 출력 장치에서 차지하는 열 수.
    // 기본: ASCII 1열, 그 밖 2열. 실제 콘솔은 기호를 1열로 그리기도 해서 ConsoleRenderer가 재서 다시 정한다(가상 함수)
    virtual int glyphColumns(const std::string& text) const;

    // ---- 공용 그리기: 위 함수들만으로 구현되어 있어 모든 자식이 그대로 물려받는다 ----

    // pos부터 width열 × height행을 빈칸으로 만든다. (영역 지우기)
    void fillRect(Point pos, int width, int height);

    // pos부터 width열 × height행 크기의 ┏━┓ 테두리를 그린다. 안쪽은 건드리지 않는다.
    // 테두리 기호가 2열로 그려지면 width를 짝수로 내리고, 1열이면 한 열씩 채운다 → 어느 콘솔에서나 바깥 크기가 같다.
    void drawFrame(Point pos, int width, int height, Color color);

    // 화면 pos부터 격자 한 칸(kCellWidth열)에 glyph(■·▣ 같은 기호)를 하나만 찍는다.
    // 기호가 1열로 그려지는 콘솔(Windows Terminal 등)이면 남은 1열은 빈칸으로 둔다.
    // → 칸마다 네모가 하나씩 떨어져 보여서, 같은 색 박스가 붙어도 칸이 나뉜다. 빈칸("  ")을 주면 칸을 비운다
    void drawBlock(Point pos, const std::string& glyph, Color color);

    // 격자 좌표 cell(열, 행) 칸을 그린다 (그리는 방법은 drawBlock과 같다).
    // origin = 격자 (0, 0) 칸의 화면 위치. 칸 하나는 화면 kCellWidth열을 차지한다.
    // 격자 왼쪽·위쪽 밖(음수 좌표) 칸은 그리지 않는다. (막 나와서 일부가 게임판 위에 걸친 박스 등)
    void drawCell(Point origin, Point cell, const std::string& glyph, Color color);

    // y줄의 가운데에 text를 쓴다 (화면 전체 폭 기준).
    // 폭은 glyphColumns로 재므로 기호가 섞여도 이 콘솔에서 실제로 가운데에 온다
    void drawCentered(int y, const std::string& text, Color color);

    // left부터 width열 범위의 가운데에 text를 쓴다 (창·게임판 안에서 가운데 맞춤). 범위보다 길면 left부터
    void drawCentered(int left, int width, int y, const std::string& text, Color color);
};
