#include "InputHandler.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#else
#include "../../win_compat.h"   // macOS/Linux: _kbhit, _getch 흉내
#endif

#ifdef _WIN32
// 콘솔 입력 이벤트에서 키 하나를 꺼내 _getch와 같은 코드로 바꾼다 (_getch는 한글 상태에서 멈춰서 쓰지 않는다)
static bool readKeyEvent(HANDLE input, int& code, int& extendedCode, bool& isNonAscii)
{
    DWORD count = 0;
    while (GetNumberOfConsoleInputEvents(input, &count) && count > 0)
    {
        INPUT_RECORD record{};
        DWORD read = 0;
        if (!ReadConsoleInputW(input, &record, 1, &read) || read == 0)
        {
            return false;
        }
        if (record.EventType != KEY_EVENT || !record.Event.KeyEvent.bKeyDown)
        {
            continue;   // 키를 뗀 이벤트, 마우스, 창 이벤트는 버린다
        }
        const WORD key = record.Event.KeyEvent.wVirtualKeyCode;
        const wchar_t letter = record.Event.KeyEvent.uChar.UnicodeChar;
        // 방향키는 _getch처럼 0xE0 + 키 코드로 바꾼다
        switch (key)
        {
        case VK_UP:
            extendedCode = 0x48;
            break;
        case VK_DOWN:
            extendedCode = 0x50;
            break;
        case VK_LEFT:
            extendedCode = 0x4B;
            break;
        case VK_RIGHT:
            extendedCode = 0x4D;
            break;
        default:
            break;
        }
        if (extendedCode != 0)
        {
            code = 0xE0;
            return true;
        }
        if (letter == 0)
        {
            continue;   // 글자가 없는 키
        }
        if (letter >= 0x80)
        {
            isNonAscii = true;   // 한글 같은 ASCII 밖 글자
            return true;
        }
        code = static_cast<int>(letter);
        return true;
    }
    return false;
}
#endif

unsigned long InputHandler::s_originalInputMode = 0;
bool InputHandler::s_hasInputMode = false;

#ifdef _WIN32
// Ctrl+C, 창 닫기 때는 소멸자가 안 불리므로 여기서 입력 모드를 되돌린다
static BOOL WINAPI restoreInputOnClose(DWORD)
{
    InputHandler::restoreInputMode();
    return FALSE;
}
#endif

InputHandler::InputHandler()
{
#ifdef _WIN32
    m_input = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    if (GetConsoleMode(m_input, &mode))
    {
        s_originalInputMode = mode;
        s_hasInputMode = true;
        SetConsoleCtrlHandler(restoreInputOnClose, TRUE);
        // 빠른 편집을 끈다 (마우스로 누르면 게임이 멈추는 기능)
        SetConsoleMode(m_input, (mode | ENABLE_EXTENDED_FLAGS) & ~static_cast<DWORD>(ENABLE_QUICK_EDIT_MODE));
    }
#endif
}

InputHandler::~InputHandler()
{
#ifdef _WIN32
    SetConsoleCtrlHandler(restoreInputOnClose, FALSE);
#endif
    restoreInputMode();
}

void InputHandler::restoreInputMode()
{
#ifdef _WIN32
    if (s_hasInputMode)
    {
        SetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), s_originalInputMode);
    }
#endif
}

Command InputHandler::poll()
{
    m_lastChar = 0;
    m_lastKeyWasNonAscii = false;
    int code = 0;
    int extendedCode = 0;

#ifdef _WIN32
    bool isNonAscii = false;
    if (!readKeyEvent(m_input, code, extendedCode, isNonAscii))
    {
        return Command::None;
    }
    if (isNonAscii)
    {
        m_lastKeyWasNonAscii = true;
        return Command::Other;
    }
#else
    if (_kbhit() == 0)
    {
        return Command::None;
    }
    code = _getch();
    // 두 번 오는 키는 두 번째 값까지 꺼낸다 (안 꺼내면 다음에 다른 키로 읽힌다)
    if (isPrefix(code))
    {
        extendedCode = _getch();
    }
    else if (code >= 0x80)
    {
        m_lastKeyWasNonAscii = true;   // 한글 같은 글자의 바이트
    }
#endif

    if (!isPrefix(code) && code >= ' ' && code <= '~')
    {
        m_lastChar = static_cast<char>(code);
    }
    return translate(code, extendedCode);
}

void InputHandler::flush()
{
#ifdef _WIN32
    FlushConsoleInputBuffer(m_input);
#else
    while (_kbhit() != 0)
    {
        static_cast<void>(_getch());   // 값은 버린다
    }
#endif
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
            return Command::Other;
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
        return Command::Other;         // 그 밖의 글자 키 (숫자는 시연 키, 영문은 이름 입력)
    }
}

bool InputHandler::isPrefix(int code)
{
    return code == kExtendedPrefix || code == kFunctionPrefix;
}
