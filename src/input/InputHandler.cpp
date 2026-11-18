#include "InputHandler.h"

#include <conio.h>   // _kbhit: 눌린 키가 쌓여 있는지 확인, _getch: 키 하나 꺼내기(화면에 찍지 않음)

Command InputHandler::poll()
{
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
            return Command::MoveLeft;
        case kArrowRight:
            return Command::MoveRight;
        case kArrowDown:
            return Command::SoftDrop;
        case kArrowUp:
            return Command::Rotate;
        default:
            return Command::Confirm;   // F1, Home 같은 그 밖의 확장 키
        }
    }
    if (code == kSpace)
    {
        return Command::HardDrop;
    }
    return Command::Confirm;           // 그 밖의 키(Enter, Esc, 글자 키 등): "아무 키나 누르세요"
}

bool InputHandler::isPrefix(int code)
{
    return code == kExtendedPrefix || code == kFunctionPrefix;
}
