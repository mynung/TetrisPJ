// Windows 전용. macOS·Linux에서는 이 파일 전체가 빠지고 AnsiRenderer가 쓰인다.
#ifdef _WIN32

#include "ConsoleRenderer.h"

#include <stdexcept>   // std::runtime_error

#ifndef NOMINMAX
#define NOMINMAX       // <Windows.h>의 min·max 매크로가 std::min·std::max를 깨뜨리지 않게
#endif
#include <Windows.h>

ConsoleRenderer::ConsoleRenderer()
    : m_back(kScreenWidth, kScreenHeight)
    , m_front(kScreenWidth, kScreenHeight)
    , m_output(nullptr)
    , m_origin()
    , m_originalColor(kDefaultColor)
    , m_originalCursorSize(25)
    , m_originalCursorVisible(true)
{
    // 0. 출력 인코딩을 이 프로그램의 문자열과 맞춘다.
    //    아래 검사에서 예외가 나도 main이 찍는 한글 메시지가 깨지지 않도록 가장 먼저 한다.
    SetConsoleOutputCP(getTargetCodePage());

    // 1. 검사는 콘솔 설정을 바꾸기 전에 끝낸다.
    //    생성자에서 예외가 나면 소멸자가 불리지 않으므로, 설정을 바꾼 뒤에 실패하면 되돌릴 기회가 없다.
    m_output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (m_output == nullptr || m_output == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(m_output, &info))
    {
        throw std::runtime_error("콘솔 창에서 실행해 주세요. (출력이 콘솔 창이 아닙니다)");
    }
    if (!fitWindow())
    {
        throw std::runtime_error("콘솔 창을 가로 80칸, 세로 25줄 이상으로 키운 뒤 다시 실행해 주세요.");
    }
    GetConsoleScreenBufferInfo(m_output, &info);   // fitWindow가 창 크기를 바꿨을 수 있으니 다시 읽는다
    m_origin = Point{info.srWindow.Left, info.srWindow.Top};

    // 2. 소멸자에서 되돌릴 값을 저장한다
    m_originalColor = info.wAttributes;
    CONSOLE_CURSOR_INFO cursor;
    if (GetConsoleCursorInfo(m_output, &cursor))
    {
        m_originalCursorSize = cursor.dwSize;
        m_originalCursorVisible = (cursor.bVisible != FALSE);
    }

    // 3. 설정 (여기부터는 예외를 던지지 않는다)
    cursor.dwSize = m_originalCursorSize;
    cursor.bVisible = FALSE;   // 깜빡이는 커서를 숨긴다 (원본은 gotoxy(77, 23)으로 구석에 치웠다)
    SetConsoleCursorInfo(m_output, &cursor);

    // 4. 보이는 창 전체를 빈칸으로 만든다 → 실제 화면이 m_front(전부 빈칸)와 같아진다
    const DWORD windowWidth = static_cast<DWORD>(info.srWindow.Right - info.srWindow.Left + 1);
    for (SHORT row = info.srWindow.Top; row <= info.srWindow.Bottom; ++row)
    {
        const COORD start = {info.srWindow.Left, row};
        DWORD written = 0;
        FillConsoleOutputCharacterA(m_output, ' ', windowWidth, start, &written);
        FillConsoleOutputAttribute(m_output, kDefaultColor, windowWidth, start, &written);
    }
}

ConsoleRenderer::~ConsoleRenderer()
{
    // 종료 뒤에 나오는 글자(오류 메시지 등)가 게임 화면 한가운데 찍히지 않게 커서를 맨 아래 줄로 보낸다
    const COORD bottom = {static_cast<SHORT>(m_origin.x), static_cast<SHORT>(m_origin.y + kScreenHeight - 1)};
    SetConsoleCursorPosition(m_output, bottom);
    SetConsoleTextAttribute(m_output, m_originalColor);

    CONSOLE_CURSOR_INFO cursor;
    cursor.dwSize = m_originalCursorSize;
    cursor.bVisible = m_originalCursorVisible ? TRUE : FALSE;
    SetConsoleCursorInfo(m_output, &cursor);
}

void ConsoleRenderer::clear()
{
    m_back.clear();
}

void ConsoleRenderer::drawText(Point pos, const std::string& text, Color color)
{
    m_back.putText(pos, text, color);
}

void ConsoleRenderer::present()
{
    bool hasColor = false;              // 이번 present에서 아직 글자 색을 정하지 않았다
    Color currentColor = Color::Gray;

    for (int y = 0; y < kScreenHeight; ++y)
    {
        for (int x = 0; x < kScreenWidth; ++x)
        {
            const Point pos{x, y};
            const ScreenCell& next = m_back.at(pos);
            if (next.isTail() || next == m_front.at(pos))
            {
                continue;   // 2열 글자의 오른쪽 절반(왼쪽 칸과 함께 출력), 또는 지금 화면과 같은 칸
            }

            if (!hasColor || next.getColor() != currentColor)
            {
                SetConsoleTextAttribute(m_output, static_cast<WORD>(next.getColor()));
                currentColor = next.getColor();
                hasColor = true;
            }

            if (m_back.isWideAt(pos))
            {
                // 2열 글자는 두 칸을 먼저 비운다.
                // 터미널이 ■ 같은 글자를 1열로 그리는 경우에도 오른쪽 칸에 이전 글자가 남지 않는다.
                writeAt(pos, "  ");
            }
            writeAt(pos, next.getGlyph());
        }
    }

    m_front = m_back;   // 이제 콘솔에 보이는 화면 = m_back
}

unsigned int ConsoleRenderer::getTargetCodePage()
{
    if (ScreenBuffer::isUtf8Build())
    {
        return 65001;   // UTF-8
    }
    return 949;         // CP949 (한국어 Windows의 기본)
}

bool ConsoleRenderer::fitWindow()
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(m_output, &info))
    {
        return false;
    }

    const int windowWidth = info.srWindow.Right - info.srWindow.Left + 1;
    const int windowHeight = info.srWindow.Bottom - info.srWindow.Top + 1;
    if (windowWidth >= kScreenWidth && windowHeight >= kScreenHeight)
    {
        return true;   // 이미 충분히 크다 (대부분 여기서 끝난다)
    }

    // 창은 버퍼(글자를 담아 두는 판)보다 클 수 없으므로 버퍼를 먼저 키운다
    const int newWidth = windowWidth < kScreenWidth ? kScreenWidth : windowWidth;
    const int newHeight = windowHeight < kScreenHeight ? kScreenHeight : windowHeight;
    COORD bufferSize = info.dwSize;
    if (bufferSize.X < newWidth)
    {
        bufferSize.X = static_cast<SHORT>(newWidth);
    }
    if (bufferSize.Y < newHeight)
    {
        bufferSize.Y = static_cast<SHORT>(newHeight);
    }
    SetConsoleScreenBufferSize(m_output, bufferSize);

    // 그다음 창을 키운다. 왼쪽 위 위치는 그대로 두되 버퍼 밖으로 나가지 않게만 맞춘다
    SHORT left = info.srWindow.Left;
    SHORT top = info.srWindow.Top;
    if (left + newWidth > bufferSize.X)
    {
        left = static_cast<SHORT>(bufferSize.X - newWidth);
    }
    if (top + newHeight > bufferSize.Y)
    {
        top = static_cast<SHORT>(bufferSize.Y - newHeight);
    }
    SMALL_RECT window;
    window.Left = left;
    window.Top = top;
    window.Right = static_cast<SHORT>(left + newWidth - 1);
    window.Bottom = static_cast<SHORT>(top + newHeight - 1);
    SetConsoleWindowInfo(m_output, TRUE, &window);

    // 정말 커졌는지 다시 확인한다 (모니터가 작거나 글꼴이 커서 못 키우는 경우가 있다)
    if (!GetConsoleScreenBufferInfo(m_output, &info))
    {
        return false;
    }
    return info.srWindow.Right - info.srWindow.Left + 1 >= kScreenWidth
        && info.srWindow.Bottom - info.srWindow.Top + 1 >= kScreenHeight;
}

void ConsoleRenderer::writeAt(Point pos, const std::string& text)
{
    COORD position;
    position.X = static_cast<SHORT>(m_origin.x + pos.x);
    position.Y = static_cast<SHORT>(m_origin.y + pos.y);
    SetConsoleCursorPosition(m_output, position);

    DWORD written = 0;
    WriteConsoleA(m_output, text.c_str(), static_cast<DWORD>(text.length()), &written, nullptr);
}

#endif // _WIN32
