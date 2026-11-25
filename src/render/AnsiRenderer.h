#pragma once
#include <string>

#include "Renderer.h"
#include "ScreenBuffer.h"

// Renderer를 macOS·Linux 터미널에 구현한 자식 클래스. (Windows에서는 ConsoleRenderer를 쓴다)
// Windows 콘솔 API 대신 ANSI 이스케이프 문자열(예: "\033[3;5H" = 3행 5열로 커서 이동)로 출력한다.
//
// 그리기 방식은 ConsoleRenderer와 같다(더블 버퍼링):
// drawText는 m_back에만 쓰고, present()가 m_front와 비교해 바뀐 칸만 터미널에 출력한다.
//
// Game·Scene은 Renderer만 알기 때문에, 이 클래스를 추가해도 그쪽 코드는 고치지 않는다.
// 어느 렌더러를 만들지는 Game.cpp 한 곳에서만 정한다.
class AnsiRenderer : public Renderer
{
public:
    // 터미널 확인(80×25 이상) → 커서 숨김 → 화면 지우기.
    // 터미널이 아니거나 창을 80×25 이상으로 만들 수 없으면 std::runtime_error
    AnsiRenderer();

    // 커서를 맨 아래 줄로 옮기고 글자 색·커서를 되돌린다
    virtual ~AnsiRenderer();

    // 복사 금지: 복사본 둘이 각자 소멸자에서 터미널을 되돌리면 설정이 꼬인다
    AnsiRenderer(const AnsiRenderer& other) = delete;
    AnsiRenderer& operator=(const AnsiRenderer& other) = delete;

    void clear() override;
    void drawText(Point pos, const std::string& text, Color color) override;
    void present() override;

private:
    static bool readWindowSize(int& columns, int& rows);   // 터미널 창 크기. 터미널이 아니면 false
    bool fitWindow();                                       // 창이 80×25보다 작으면 키워 본다. 끝나고 80×25 이상이면 true
    bool syncWindow();                                      // 창 크기가 바뀌었으면 화면을 비우고 전체를 다시 그리게 한다. 80×25 이상이면 true
    static std::string colorCode(Color color);              // Color(Windows 콘솔 색 번호) → ANSI 글자색 문자열
    static std::string moveCode(Point pos);                 // 화면 좌표 → ANSI 커서 이동 문자열

    ScreenBuffer m_back;    // 이번 프레임에 그리는 중인 화면
    ScreenBuffer m_front;   // 지금 터미널에 보이는 화면
    int m_columns = 0;      // 마지막으로 확인한 창 크기 (바뀌면 전체를 다시 그린다)
    int m_rows = 0;
};
