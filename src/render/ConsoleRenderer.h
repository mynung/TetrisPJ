#pragma once
#include <string>

#include "Renderer.h"
#include "ScreenBuffer.h"

// Renderer의 Windows 콘솔 구현. 더블 버퍼링으로 바뀐 칸만 출력한다
class ConsoleRenderer : public Renderer
{
public:
    // 콘솔 창이 아니면 std::runtime_error
    ConsoleRenderer();

    // 글자 색과 커서를 되돌린다 (출력 인코딩은 그대로 둔다)
    virtual ~ConsoleRenderer();

    // 복사 금지 (소멸자가 콘솔을 되돌리므로)
    ConsoleRenderer(const ConsoleRenderer& other) = delete;
    ConsoleRenderer& operator=(const ConsoleRenderer& other) = delete;

    void clear() override;
    void drawText(Point pos, const std::string& text, Color color) override;
    void present() override;
    int glyphColumns(const std::string& text) const override;   // 시작할 때 잰 폭

    // 콘솔 출력 인코딩을 맞춘다
    static void prepareOutputEncoding();

    // 원래 글자 색, 커서로 되돌린다 (Ctrl+C 처리기도 쓰므로 static)
    static void restoreConsole();

private:
    static unsigned int getTargetCodePage();            // UTF-8: 65001, CP949: 949
    bool fitWindow();
    bool syncWindow();
    void clearWindow();
    void hideCursor();
    void measureGlyphs();
    void writeAt(Point pos, const std::string& text);

    static constexpr unsigned short kDefaultColor = static_cast<unsigned short>(Color::Gray);   // 검은 바탕에 회색 글자
    static constexpr int kResizeWaitMs = 100;

    ScreenBuffer m_back;                   // 이번 프레임에 그리는 화면
    ScreenBuffer m_front;                  // 지금 콘솔에 보이는 화면
    void* m_output;                        // HANDLE (헤더에 <Windows.h>를 넣지 않으려고 void*)
    Point m_origin;                        // 콘솔 창 안에서 화면 (0, 0)의 위치
    int m_windowWidth = 0;
    int m_windowHeight = 0;

    // 끝날 때 되돌릴 원래 콘솔 상태 (Ctrl+C 처리기도 읽는다)
    static unsigned short s_originalColor;
    static unsigned long s_originalCursorSize;
    static bool s_originalCursorVisible;
    static Point s_bottomLeft;                   // 게임 화면 맨 아래 줄 왼쪽
};
