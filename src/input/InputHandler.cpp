#include "InputHandler.h"

#ifdef _WIN32
#include <conio.h>   // _kbhit: 눌린 키가 쌓여 있는지 확인, _getch: 키 하나 꺼내기(화면에 찍지 않음)
#else
#include "../../win_compat.h"   // macOS·Linux: 같은 _kbhit·_getch를 흉내낸다. 방향키도 0xE0 + 키 코드로 바꿔 주므로 translate는 그대로 쓴다
#endif

Command InputHandler::poll()
{
    m_lastChar = 0;
    if (_kbhit() == 0)
    {
        return Command::None;
    }

    const int code = _getch();
    // 값이 두 번 오는 키는 두 번째 값까지 꼭 꺼낸다.
    // 안 꺼내면 다음 poll에서 두 번째 값(예: 0x48)이 'H' 키를 누른 것처럼 읽힌다.
    int extendedCode = 0;
    if (isPrefix(code))
    {
        extendedCode = _getch();
    }
    else if (code >= ' ' && code <= '~')
    {
        m_lastChar = static_cast<char>(code);   // 화면에 찍을 수 있는 ASCII 글자
    }
    return translate(code, extendedCode);
}

void InputHandler::flush()
{
    while (_kbhit() != 0)
    {
        _getch();   // 값이 두 번 오는 키도 이 반복에서 두 값이 함께 버려진다
    }
}

Command InputHandler::translate(int code, int extendedCode)
{
    if (isPrefix(code))
    {
        switch (extendedCode)
        {
        case kArrowLeft:
            return Command::Left;
        case kArrowRight:
            return Command::Right;
        case kArrowDown:
            return Command::Down;
        case kArrowUp:
            return Command::Up;
        default:
            return Command::Other;     // F1, Home 같은 그 밖의 확장 키
        }
    }

    switch (code)
    {
    case kSpace:
        return Command::Drop;
    case kEnter:
    case kNewLine:
        return Command::Confirm;
    case kEscape:
        return Command::Cancel;
    case kBackspace:
    case kDelete:
        return Command::Backspace;
    case 'p':
    case 'P':
        return Command::Pause;
    case 'c':
    case 'C':
        return Command::DemoClear;
    case 'f':
    case 'F':
        return Command::DemoFail;
    default:
        return Command::Other;         // 그 밖의 글자 키: "아무 키나 누르세요"에서만 의미가 있다
    }
}

bool InputHandler::isPrefix(int code)
{
    return code == kExtendedPrefix || code == kFunctionPrefix;
}
