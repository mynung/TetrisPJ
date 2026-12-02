#pragma once
#include "../common/GameTypes.h"

// 키보드 입력을 Command로 번역한다
class InputHandler
{
public:
    // 빠른 편집을 끄고 소멸자에서 되돌린다
    InputHandler();
    ~InputHandler();
    InputHandler(const InputHandler& other) = delete;
    InputHandler& operator=(const InputHandler& other) = delete;

    // 쌓인 키 하나를 Command로 꺼낸다. 없으면 기다리지 않고 None
    Command poll();

    // 쌓인 키를 모두 버린다
    void flush();

    // 마지막 poll()의 키가 글자였으면 그 글자, 아니면 0 (이름 입력용)
    char lastChar() const { return m_lastChar; }

    // 마지막 poll()의 키가 ASCII 밖 글자였나 (한/영 키가 한글 상태)
    bool lastKeyWasNonAscii() const { return m_lastKeyWasNonAscii; }

    // 키 코드 → Command. 콘솔 없이 시험할 수 있게 static으로 뺐다
    static Command translate(int code, int extendedCode);

    // 원래 입력 모드로 되돌린다 (Ctrl+C 처리기도 쓰므로 static)
    static void restoreInputMode();

private:
    static bool isPrefix(int code);

    // _getch() 키 코드
    static constexpr int kExtendedPrefix = 0xE0;   // 방향키 등의 첫 값
    static constexpr int kFunctionPrefix = 0x00;   // F1~F10 등의 첫 값
    static constexpr int kArrowUp = 0x48;
    static constexpr int kArrowDown = 0x50;
    static constexpr int kArrowLeft = 0x4B;
    static constexpr int kArrowRight = 0x4D;
    static constexpr int kSpace = ' ';
    static constexpr int kEnter = '\r';        // Enter (Windows)
    static constexpr int kNewLine = '\n';      // Enter (macOS/Linux)
    static constexpr int kEscape = 27;
    static constexpr int kBackspace = 8;       // Backspace (Windows)
    static constexpr int kDelete = 127;        // Backspace (macOS/Linux)

    char m_lastChar = 0;
    bool m_lastKeyWasNonAscii = false;
    void* m_input = nullptr;                 // HANDLE (헤더에 <Windows.h>를 넣지 않으려고 void*)

    // 끝날 때 되돌릴 원래 입력 모드 (Ctrl+C 처리기도 읽는다)
    static unsigned long s_originalInputMode;   // Windows의 DWORD
    static bool s_hasInputMode;
};
