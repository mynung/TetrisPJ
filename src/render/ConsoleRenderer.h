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
// 글자 색·커서는 생성자에서 바꾸고 소멸자에서 되돌린다. 창·버퍼 크기는 키우기만 하고 되돌리지 않는다.
// 예외 때문에 프로그램이 중간에 끝나도 소멸자는 불리므로 글자 색·커서가 원래대로 돌아온다.
// Ctrl+C·창 닫기로 끝날 때는 소멸자가 불리지 않으므로, Windows가 부르는 처리기에서 같은 restoreConsole()을 부른다.
class ConsoleRenderer : public Renderer
{
public:
    // 출력 인코딩 설정 → 창이 작으면 키워 보기 → 기호 폭 재기 → 커서 숨김 → 화면 지우기.
    // 콘솔 창이 아니면 std::runtime_error. 창을 키우지 못하면 present()가 안내를 띄우고 커질 때까지 기다린다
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
    int glyphColumns(const std::string& text) const override;   // 시작할 때 잰 실제 폭

    // 콘솔 출력 인코딩(코드 페이지)을 이 프로그램의 문자열에 맞춘다. 게임 화면을 만들기 전에 main도 부른다
    static void prepareOutputEncoding();

    // 생성자가 저장해 둔 원래 글자 색·커서로 되돌리고, 커서를 게임 화면 맨 아래 줄로 보낸다.
    // 소멸자와 Ctrl+C·창 닫기 처리기가 함께 쓴다 (처리기는 객체 없이 불리므로 static)
    static void restoreConsole();

private:
    static unsigned int getTargetCodePage();            // 문자열 인코딩에 맞는 콘솔 코드 페이지 (UTF-8: 65001, CP949: 949)
    bool fitWindow();                                   // 창이 80×25보다 작으면 키워 본다. 끝나고 80×25 이상이면 true
    bool syncWindow();                                  // 창 크기·위치가 바뀌었으면 화면을 비우고 전체를 다시 그리게 한다. 80×25 이상이면 true
    void clearWindow();                                 // 지금 보이는 창 전체를 빈칸으로 만든다
    void hideCursor();
    void measureGlyphs();                               // 게임이 쓰는 기호가 이 콘솔에서 몇 열로 그려지는지 잰다
    void writeAt(Point pos, const std::string& text);   // 콘솔의 pos 위치에 text를 바로 출력한다

    static constexpr unsigned short kDefaultColor = static_cast<unsigned short>(Color::Gray);   // 검은 바탕에 회색 글자
    static constexpr int kResizeWaitMs = 100;               // 창이 작을 때 다시 확인하는 간격

    ScreenBuffer m_back;                   // 이번 프레임에 그리는 중인 화면
    ScreenBuffer m_front;                  // 지금 콘솔에 보이는 화면
    void* m_output;                        // 콘솔 출력 핸들. Windows의 HANDLE은 void*라서 헤더에 <Windows.h> 없이 이렇게 둔다
    Point m_origin;                        // 콘솔 창 안에서 우리 화면 (0, 0)의 실제 위치
    int m_windowWidth = 0;                 // 마지막으로 확인한 창 크기 (바뀌면 전체를 다시 그린다)
    int m_windowHeight = 0;

    // 끝날 때 되돌릴 원래 콘솔 상태. Ctrl+C 처리기(객체 없이 불리는 함수)도 읽어야 해서 static 멤버로 둔다.
    // ConsoleRenderer는 프로그램에 하나뿐이라 값도 하나면 된다
    static unsigned short s_originalColor;       // 글자 색
    static unsigned long s_originalCursorSize;   // 커서 크기
    static bool s_originalCursorVisible;         // 커서 표시 여부
    static Point s_bottomLeft;                   // 게임 화면 맨 아래 줄 왼쪽 (끝난 뒤 글자가 화면 한가운데 찍히지 않게)
};
