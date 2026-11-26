#pragma once
#include "../common/GameTypes.h"   // Command: 팀 공통 타입

// 키보드 입력을 Command(게임 명령)로 번역한다. 콘솔 키 입력 함수(conio)는 이 클래스(.cpp) 안에서만 쓴다.
// 장면은 키 코드(0xE0, 0x48 같은 숫자)를 몰라도 되고, 키 배치를 바꿀 때는 translate만 고치면 된다.
class InputHandler
{
public:
    // 쌓여 있는 키 하나를 꺼내 Command로 돌려준다. 눌린 키가 없으면 기다리지 않고 Command::None.
    // 한 프레임에 키가 여러 개 쌓였으면 None이 나올 때까지 반복해서 부르면 된다.
    Command poll();

    // 쌓여 있는 키를 모두 버린다. 장면이 바뀔 때 부르면 이전 장면에서 연타한 키가 넘어오지 않는다.
    void flush();

    // 마지막 poll()에서 꺼낸 키가 글자(영문·숫자·기호, 공백 포함)였으면 그 글자, 아니면 0.
    // 이름 입력처럼 "어떤 글자를 눌렀나"가 필요한 장면만 쓴다 (P를 눌러도 Command는 Pause, 글자는 'P')
    char lastChar() const { return m_lastChar; }

    // 키 코드 → Command 번역 규칙. 콘솔 없이 시험할 수 있게 static 멤버 함수로 따로 뺐다.
    // code: 키를 누르고 처음 받은 값, extendedCode: 방향키처럼 값이 두 번 오는 키의 두 번째 값(없으면 0)
    static Command translate(int code, int extendedCode);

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
};
