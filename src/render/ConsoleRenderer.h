#pragma once
#include <string>

#include "Renderer.h"
#include "ScreenBuffer.h"

// Renderer를 Windows 콘솔에 구현한 자식 클래스. Windows 콘솔 API는 이 클래스(.cpp) 안에서만 쓴다.
//
// 그리기 방식(더블 버퍼링): drawText는 m_back(이번에 그리는 화면)에만 쓰고,
// present()가 m_front(지금 콘솔에 보이는 화면)와 비교해서 바뀐 칸만 콘솔에 출력한다.
// → 장면이 같은 내용을 다시 그려도 콘솔에는 아무것도 나가지 않으므로 화면이 깜빡이지 않는다.
//
// 콘솔 설정은 생성자에서 바꾸고 소멸자에서 되돌린다.
// 예외 때문에 프로그램이 중간에 끝나도 소멸자는 불리므로 글자 색·커서가 원래대로 돌아온다.
class ConsoleRenderer : public Renderer
{
public:
    // 출력 인코딩 설정 → 창 크기 확인(80×25 이상) → 커서 숨김 → 화면 지우기.
    // 콘솔 창이 아니거나 창을 80×25 이상으로 만들 수 없으면 std::runtime_error
    ConsoleRenderer();

    // 글자 색과 커서를 원래대로 되돌린다.
    // 출력 인코딩(코드 페이지)은 되돌리지 않는다: 종료 직후 main이 찍는 한글 메시지가 깨지지 않게.
    virtual ~ConsoleRenderer();

    // 복사 금지: 복사본 둘이 각자 소멸자에서 콘솔을 '원래대로' 돌리면 설정이 꼬인다
    ConsoleRenderer(const ConsoleRenderer& other) = delete;
    ConsoleRenderer& operator=(const ConsoleRenderer& other) = delete;

    void clear() override;
    void drawText(Point pos, const std::string& text, Color color) override;
    void present() override;

private:
    static unsigned int getTargetCodePage();            // 문자열 인코딩에 맞는 콘솔 코드 페이지 (UTF-8: 65001, CP949: 949)
    bool fitWindow();                                   // 창이 80×25보다 작으면 키워 본다. 끝나고 80×25 이상이면 true
    bool syncWindow();                                  // 창 크기·위치가 바뀌었으면 화면을 비우고 전체를 다시 그리게 한다. 80×25 이상이면 true
    void clearWindow();                                 // 지금 보이는 창 전체를 빈칸으로 만든다
    void hideCursor();
    void writeAt(Point pos, const std::string& text);   // 콘솔의 pos 위치에 text를 바로 출력한다

    static constexpr unsigned short kDefaultColor = static_cast<unsigned short>(Color::Gray);   // 검은 바탕에 회색 글자
    static const int kResizeWaitMs = 100;               // 창이 작을 때 다시 확인하는 간격

    ScreenBuffer m_back;                   // 이번 프레임에 그리는 중인 화면
    ScreenBuffer m_front;                  // 지금 콘솔에 보이는 화면
    void* m_output;                        // 콘솔 출력 핸들. Windows의 HANDLE은 void*라서 헤더에 <Windows.h> 없이 이렇게 둔다
    Point m_origin;                        // 콘솔 창 안에서 우리 화면 (0, 0)의 실제 위치
    int m_windowWidth = 0;                 // 마지막으로 확인한 창 크기 (바뀌면 전체를 다시 그린다)
    int m_windowHeight = 0;
    unsigned short m_originalColor;        // 소멸자에서 되돌릴 글자 색
    unsigned long m_originalCursorSize;    // 소멸자에서 되돌릴 커서 크기
    bool m_originalCursorVisible;          // 소멸자에서 되돌릴 커서 표시 여부
};
