#pragma once
#include "../common/GameTypes.h"   // Command: 팀 공통 타입

// 키보드 입력을 Command(게임 명령)로 번역한다. 키를 읽는 콘솔 함수는 이 클래스(.cpp) 안에서만 쓴다.
//   Windows: 콘솔 입력 이벤트를 직접 읽는다(ReadConsoleInputW). macOS·Linux: conio 흉내(win_compat.h의 _kbhit·_getch)
// 장면은 키 코드(0xE0, 0x48 같은 숫자)를 몰라도 되고, 키 배치를 바꿀 때는 translate만 고치면 된다.
class InputHandler
{
public:
    // Windows 콘솔의 빠른 편집(QuickEdit: 마우스로 누르면 글자 선택이 시작돼 게임이 멈추는 기능)을 끈다.
    // 소멸자에서 원래대로 되돌리고, Ctrl+C·창 닫기로 끝날 때(소멸자가 안 불림)도 처리기가 되돌린다.
    // 콘솔 상태를 바꾸므로 복사는 막는다
    InputHandler();
    ~InputHandler();
    InputHandler(const InputHandler& other) = delete;
    InputHandler& operator=(const InputHandler& other) = delete;

    // 쌓여 있는 키 하나를 꺼내 Command로 돌려준다. 눌린 키가 없으면 기다리지 않고 Command::None.
    // 한 프레임에 키가 여러 개 쌓였으면 None이 나올 때까지 반복해서 부르면 된다.
    Command poll();

    // 쌓여 있는 키를 모두 버린다. 장면이 바뀔 때 부르면 이전 장면에서 연타한 키가 넘어오지 않는다.
    void flush();

    // 마지막 poll()에서 꺼낸 키가 글자(영문·숫자·기호, 공백 포함)였으면 그 글자, 아니면 0.
    // 이름 입력처럼 "어떤 글자를 눌렀나"가 필요한 장면만 쓴다 (P를 눌러도 Command는 Pause, 글자는 'P')
    char lastChar() const { return m_lastChar; }

    // 마지막 poll()에서 꺼낸 키가 ASCII 밖의 글자였나 (한/영 키가 한글 상태일 때 영문 키를 누르면 이렇게 들어온다).
    // 장면은 이것을 보고 "한/영 키를 눌러 영문으로" 안내를 띄운다
    bool lastKeyWasNonAscii() const { return m_lastKeyWasNonAscii; }

    // 키 코드 → Command 번역 규칙. 콘솔 없이 시험할 수 있게 static 멤버 함수로 따로 뺐다.
    // code: 키를 누르고 처음 받은 값, extendedCode: 방향키처럼 값이 두 번 오는 키의 두 번째 값(없으면 0).
    // 값은 원본 tetris.cpp의 _getch와 같다 (Windows에서 이벤트로 읽은 키도 이 값으로 바꿔 넘긴다)
    static Command translate(int code, int extendedCode);

    // 생성자가 저장해 둔 원래 콘솔 입력 모드로 되돌린다 (Windows만, 저장한 적 없으면 아무것도 안 함).
    // 소멸자와 Ctrl+C·창 닫기 처리기가 함께 쓴다 (처리기는 객체 없이 불리므로 static)
    static void restoreInputMode();

private:
    static bool isPrefix(int code);   // 값이 두 번 오는 키의 첫 값인가

    // _getch()가 돌려주는 키 코드 (원본 tetris.cpp와 같은 값)
    static constexpr int kExtendedPrefix = 0xE0;   // 방향키 등: 이 값 다음에 키 코드가 한 번 더 온다
    static constexpr int kFunctionPrefix = 0x00;   // F1~F10, 숫자 패드 방향키: 이 값 다음에 키 코드가 한 번 더 온다
    static constexpr int kArrowUp = 0x48;
    static constexpr int kArrowDown = 0x50;
    static constexpr int kArrowLeft = 0x4B;
    static constexpr int kArrowRight = 0x4D;
    static constexpr int kSpace = ' ';
    static constexpr int kEnter = '\r';        // Windows _getch의 Enter
    static constexpr int kNewLine = '\n';      // macOS·Linux 터미널의 Enter
    static constexpr int kEscape = 27;
    static constexpr int kBackspace = 8;       // Windows _getch의 Backspace
    static constexpr int kDelete = 127;        // macOS·Linux 터미널의 Backspace

    char m_lastChar = 0;
    bool m_lastKeyWasNonAscii = false;
    void* m_input = nullptr;                 // 콘솔 입력 핸들. Windows의 HANDLE은 void*라서 헤더에 <Windows.h> 없이 이렇게 둔다

    // 끝날 때 되돌릴 원래 입력 모드. Ctrl+C 처리기(객체 없이 불리는 함수)도 읽어야 해서 static 멤버로 둔다
    static unsigned long s_originalInputMode;   // Windows의 DWORD
    static bool s_hasInputMode;                 // 입력 모드를 읽어 두었나 (콘솔이 아니면 false)
};
