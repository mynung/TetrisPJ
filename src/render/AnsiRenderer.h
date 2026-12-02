#pragma once
#include <string>

#include "Renderer.h"
#include "ScreenBuffer.h"

// Renderer의 macOS/Linux 터미널 구현 (ANSI 이스케이프 문자열, 더블 버퍼링)
class AnsiRenderer : public Renderer
{
public:
    // 터미널이 아니거나 80×25 이상으로 못 키우면 std::runtime_error
    AnsiRenderer();

    // 글자 색, 커서를 되돌린다
    virtual ~AnsiRenderer();

    // 복사 금지 (소멸자가 터미널을 되돌리므로)
    AnsiRenderer(const AnsiRenderer& other) = delete;
    AnsiRenderer& operator=(const AnsiRenderer& other) = delete;

    void clear() override;
    void drawText(Point pos, const std::string& text, Color color) override;
    void present() override;

private:
    static bool readWindowSize(int& columns, int& rows);   // 터미널이 아니면 false
    bool fitWindow();
    bool syncWindow();
    static std::string colorCode(Color color);
    static std::string moveCode(Point pos);

    ScreenBuffer m_back;    // 이번 프레임에 그리는 화면
    ScreenBuffer m_front;   // 지금 터미널에 보이는 화면
    int m_columns = 0;
    int m_rows = 0;
};
