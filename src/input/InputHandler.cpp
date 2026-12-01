#include "InputHandler.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX     // <Windows.h>의 min·max 매크로가 std::min·std::max를 깨뜨리지 않게
#endif
#include <Windows.h> // 콘솔 입력 이벤트 읽기, 빠른 편집 끄기
#else
#include "../../win_compat.h"   // macOS·Linux: _kbhit·_getch를 흉내낸다. 방향키도 0xE0 + 키 코드로 바꿔 주므로 translate는 그대로 쓴다
#endif

#ifdef _WIN32
// 쌓인 콘솔 입력 이벤트에서 "키를 누른" 이벤트 하나를 꺼내 _getch와 같은 키 코드로 바꾼다. 없으면 false.
// _getch를 쓰지 않는 이유: 콘솔 입력 코드 페이지가 UTF-8(65001)이면 한글 글자를 한 번 받은 뒤로
// 키를 더 돌려주지 않아 게임이 조작 불능이 된다 (한/영 키가 한글 상태일 때 영문 키를 누르면 생긴다).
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
            continue;   // 키를 뗀 이벤트, 마우스·창 크기 이벤트는 버린다
        }
        const WORD key = record.Event.KeyEvent.wVirtualKeyCode;
        const wchar_t letter = record.Event.KeyEvent.uChar.UnicodeChar;
        // 방향키는 글자가 없으므로 가상 키 코드로 알아보고, _getch처럼 0xE0 + 키 코드로 바꾼다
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
            continue;   // Shift·Ctrl·F1처럼 글자가 없는 키
        }
        if (letter >= 0x80)
        {
            isNonAscii = true;   // 한글 같은 ASCII 밖 글자
            return true;
        }
        code = static_cast<int>(letter);   // ASCII 글자·Enter('\r')·Esc(27)·Backspace(8)·Space
        return true;
    }
    return false;
}
#endif

// static 멤버 (클래스 안에서는 선언만 했으므로 여기서 만든다)
unsigned long InputHandler::s_originalInputMode = 0;
bool InputHandler::s_hasInputMode = false;

#ifdef _WIN32
// Ctrl+C·창 닫기로 끝날 때 Windows가 부르는 함수. 소멸자가 불리지 않으므로 여기서 빠른 편집을 되돌린다.
// FALSE: 다음 처리기(글자 색·커서 되돌리기)와 원래 동작(프로그램 끝내기)을 이어서 하라는 뜻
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
        // 빠른 편집(마우스로 누르면 글자 선택이 시작돼 게임이 멈추는 기능)을 끈다. ENABLE_EXTENDED_FLAGS를 함께 줘야 바뀐다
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
    // 값이 두 번 오는 키는 두 번째 값까지 꼭 꺼낸다.
    // 안 꺼내면 다음 poll에서 두 번째 값(예: 0x48)이 'H' 키를 누른 것처럼 읽힌다.
    if (isPrefix(code))
    {
        extendedCode = _getch();
    }
    else if (code >= 0x80)
    {
        m_lastKeyWasNonAscii = true;   // 한글 같은 글자의 바이트 (한 글자가 여러 번에 나뉘어 온다)
    }
#endif

    if (!isPrefix(code) && code >= ' ' && code <= '~')
    {
        m_lastChar = static_cast<char>(code);   // 화면에 찍을 수 있는 ASCII 글자
    }
    return translate(code, extendedCode);
}

void InputHandler::flush()
{
#ifdef _WIN32
    FlushConsoleInputBuffer(m_input);   // 쌓인 입력 이벤트를 모두 버린다
#else
    while (_kbhit() != 0)
    {
        static_cast<void>(_getch());   // 값은 일부러 버린다. 두 번 오는 키도 이 반복에서 두 값이 함께 버려진다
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
        return Command::Other;         // 그 밖의 글자 키 (숫자는 시연 키, 영문은 이름 입력에서 lastChar로 쓴다)
    }
}

bool InputHandler::isPrefix(int code)
{
    return code == kExtendedPrefix || code == kFunctionPrefix;
}
