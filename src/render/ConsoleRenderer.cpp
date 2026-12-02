// Windows 전용 (macOS/Linux 빌드에서는 빠진다)
#ifdef _WIN32

#include "ConsoleRenderer.h"

#include <array>
#include <stdexcept>
#include <vector>

#include "../common/Clock.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

// 게임이 쓰는 기호들 (콘솔마다 1열 또는 2열이라 시작할 때 잰다)
constexpr std::array<const char*, 20> kMeasuredGlyphs = {
    "■", "□", "▣", "▤", "▩", "▒", "━", "┃", "┏", "┓", "┗", "┛", "·", "…", "←", "↑", "→", "↓", "▶", "▼"};

// 생성자가 실제 값으로 바꾼다
unsigned short ConsoleRenderer::s_originalColor = static_cast<unsigned short>(Color::Gray);
unsigned long ConsoleRenderer::s_originalCursorSize = 25;
bool ConsoleRenderer::s_originalCursorVisible = true;
Point ConsoleRenderer::s_bottomLeft = {0, Renderer::kScreenHeight - 1};

// Ctrl+C, 창 닫기 때는 소멸자가 안 불리므로 여기서 콘솔을 되돌린다
static BOOL WINAPI restoreConsoleOnClose(DWORD)
{
    ConsoleRenderer::restoreConsole();
    return FALSE;
}

ConsoleRenderer::ConsoleRenderer()
    : m_back(kScreenWidth, kScreenHeight)
    , m_front(kScreenWidth, kScreenHeight)
    , m_output(nullptr)
    , m_origin()
{
    // 출력 인코딩부터 맞춘다 (main의 한글 오류 메시지가 깨지지 않게)
    prepareOutputEncoding();

    // 검사는 콘솔 설정을 바꾸기 전에 끝낸다 (생성자에서 예외가 나면 소멸자가 안 불린다)
    m_output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (m_output == nullptr || m_output == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(m_output, &info))
    {
        throw std::runtime_error("콘솔 창에서 실행해 주세요. (출력이 콘솔 창이 아닙니다)");
    }
    // 창이 작으면 키워 본다. 못 키우면 present()가 안내를 띄우고 기다린다
    fitWindow();

    // 끝날 때 되돌릴 값을 저장한다
    s_originalColor = info.wAttributes;
    CONSOLE_CURSOR_INFO cursor;
    if (GetConsoleCursorInfo(m_output, &cursor))
    {
        s_originalCursorSize = cursor.dwSize;
        s_originalCursorVisible = (cursor.bVisible != FALSE);
    }

    // 설정
    SetConsoleCtrlHandler(restoreConsoleOnClose, TRUE);
    measureGlyphs();
    // 커서를 숨기고 창을 비워 m_front(빈칸)와 맞춘다
    syncWindow();
}

ConsoleRenderer::~ConsoleRenderer()
{
    SetConsoleCtrlHandler(restoreConsoleOnClose, FALSE);
    restoreConsole();
}

void ConsoleRenderer::restoreConsole()
{
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);

    // 종료 뒤 글자가 화면 가운데 찍히지 않게 커서를 맨 아래로
    const COORD bottom = {static_cast<SHORT>(s_bottomLeft.x), static_cast<SHORT>(s_bottomLeft.y)};
    SetConsoleCursorPosition(output, bottom);
    SetConsoleTextAttribute(output, s_originalColor);

    CONSOLE_CURSOR_INFO cursor;
    cursor.dwSize = s_originalCursorSize;
    cursor.bVisible = s_originalCursorVisible ? TRUE : FALSE;
    SetConsoleCursorInfo(output, &cursor);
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
    // 창이 80×25보다 작으면 커질 때까지 안내를 띄우고 기다린다
    bool hasWaited = false;
    while (!syncWindow())
    {
        Clock::sleepMs(kResizeWaitMs);
        hasWaited = true;
    }
    if (hasWaited)
    {
        // 기다리는 동안 누른 키는 버린다
        FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    }

    bool hasColor = false;
    Color currentColor = Color::Gray;

    for (int y = 0; y < kScreenHeight; ++y)
    {
        for (int x = 0; x < kScreenWidth; ++x)
        {
            const Point pos{x, y};
            const ScreenCell& next = m_back.at(pos);
            if (next.isTail() || next == m_front.at(pos))
            {
                continue;   // 2열 글자의 오른쪽 절반이거나 바뀌지 않은 칸
            }

            if (!hasColor || next.getColor() != currentColor)
            {
                SetConsoleTextAttribute(m_output, static_cast<WORD>(next.getColor()));
                currentColor = next.getColor();
                hasColor = true;
            }

            if (m_back.isWideAt(pos))
            {
                // 2열 글자는 두 칸을 먼저 비운다 (1열로 그리는 터미널 대비)
                writeAt(pos, "  ");
            }
            writeAt(pos, next.getGlyph());
        }
    }

    m_front = m_back;
}

int ConsoleRenderer::glyphColumns(const std::string& text) const
{
    int columns = 0;
    std::size_t index = 0;
    while (index < text.length())
    {
        columns += m_back.columnsAt(text, index);
        index += ScreenBuffer::glyphBytes(text, index);
    }
    return columns;
}

void ConsoleRenderer::prepareOutputEncoding()
{
    SetConsoleOutputCP(getTargetCodePage());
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
        return true;
    }

    // 창은 버퍼보다 클 수 없어서 버퍼를 먼저 키운다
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

    // 그다음 창을 키운다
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

    // 정말 커졌는지 확인한다 (모니터가 작으면 못 키울 수 있다)
    if (!GetConsoleScreenBufferInfo(m_output, &info))
    {
        return false;
    }
    return info.srWindow.Right - info.srWindow.Left + 1 >= kScreenWidth
        && info.srWindow.Bottom - info.srWindow.Top + 1 >= kScreenHeight;
}

bool ConsoleRenderer::syncWindow()
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(m_output, &info))
    {
        return true;   // 창 정보를 못 읽으면 그냥 그린다
    }
    const int width = info.srWindow.Right - info.srWindow.Left + 1;
    const int height = info.srWindow.Bottom - info.srWindow.Top + 1;
    const Point origin = {info.srWindow.Left, info.srWindow.Top};
    const bool fits = width >= kScreenWidth && height >= kScreenHeight;
    if (width == m_windowWidth && height == m_windowHeight && origin == m_origin)
    {
        return fits;
    }

    // 창 크기가 바뀌면 콘솔이 글자를 다시 배치하므로 화면을 비우고 전체를 다시 그린다
    m_windowWidth = width;
    m_windowHeight = height;
    m_origin = origin;
    s_bottomLeft = Point{origin.x, origin.y + kScreenHeight - 1};
    hideCursor();   // 창 크기를 바꾸면 커서가 다시 보이는 콘솔이 있다
    clearWindow();
    m_front.clear();

    if (!fits)
    {
        SetConsoleTextAttribute(m_output, static_cast<WORD>(Color::Yellow));
        writeAt(Point{0, 0}, "창을 80x25 이상으로");
        writeAt(Point{0, 1}, "키워 주세요.");
        writeAt(Point{0, 2}, "(끝내려면 Ctrl+C)");
    }
    return fits;
}

void ConsoleRenderer::clearWindow()
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(m_output, &info))
    {
        return;
    }
    const DWORD windowWidth = static_cast<DWORD>(info.srWindow.Right - info.srWindow.Left + 1);
    for (SHORT row = info.srWindow.Top; row <= info.srWindow.Bottom; ++row)
    {
        const COORD start = {info.srWindow.Left, row};
        DWORD written = 0;
        FillConsoleOutputCharacterA(m_output, ' ', windowWidth, start, &written);
        FillConsoleOutputAttribute(m_output, kDefaultColor, windowWidth, start, &written);
    }
}

void ConsoleRenderer::hideCursor()
{
    CONSOLE_CURSOR_INFO cursor;
    cursor.dwSize = s_originalCursorSize;
    cursor.bVisible = FALSE;
    SetConsoleCursorInfo(m_output, &cursor);
}

void ConsoleRenderer::measureGlyphs()
{
    // 기호를 안 보이게 찍어 보고 커서가 움직인 칸 수로 폭을 잰다 (콘솔, 글꼴마다 다르다)
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(m_output, &info))
    {
        return;   // 못 재면 기본값(2열)
    }
    const COORD start = {info.srWindow.Left, info.srWindow.Top};
    SetConsoleTextAttribute(m_output, static_cast<WORD>(Color::Black));

    std::vector<std::string> narrow;
    for (const char* glyph : kMeasuredGlyphs)
    {
        const std::string text = glyph;
        SetConsoleCursorPosition(m_output, start);
        DWORD written = 0;
        WriteConsoleA(m_output, text.c_str(), static_cast<DWORD>(text.length()), &written, nullptr);

        CONSOLE_SCREEN_BUFFER_INFO after;
        if (GetConsoleScreenBufferInfo(m_output, &after) && after.dwCursorPosition.X - start.X == 1)
        {
            narrow.push_back(text);
        }
    }
    SetConsoleTextAttribute(m_output, s_originalColor);
    m_back.setNarrowGlyphs(narrow);
    m_front.setNarrowGlyphs(narrow);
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
