// Windows 전용. macOS·Linux에서는 이 파일 전체가 빠지고 AnsiRenderer가 쓰인다.
#ifdef _WIN32

#include "ConsoleRenderer.h"

#include <array>
#include <stdexcept>   // std::runtime_error
#include <vector>

#include "../common/Clock.h"

#ifndef NOMINMAX
#define NOMINMAX       // <Windows.h>의 min·max 매크로가 std::min·std::max를 깨뜨리지 않게
#endif
#include <Windows.h>

// 게임이 쓰는 기호들. 콘솔(터미널 종류·글꼴·코드 페이지)에 따라 1열 또는 2열로 그려져서 시작할 때 잰다
constexpr std::array<const char*, 20> kMeasuredGlyphs = {
    "■", "□", "▣", "▤", "▩", "▒", "━", "┃", "┏", "┓", "┗", "┛", "·", "…", "←", "↑", "→", "↓", "▶", "▼"};

// static 멤버 (클래스 안에서는 선언만 했으므로 여기서 만든다). 생성자가 실제 값으로 바꾼다
unsigned short ConsoleRenderer::s_originalColor = static_cast<unsigned short>(Color::Gray);
unsigned long ConsoleRenderer::s_originalCursorSize = 25;
bool ConsoleRenderer::s_originalCursorVisible = true;
Point ConsoleRenderer::s_bottomLeft = {0, Renderer::kScreenHeight - 1};

// Ctrl+C·창 닫기로 끝날 때 Windows가 따로 부르는 함수. 이때는 소멸자가 불리지 않아서 여기서 콘솔을 되돌린다.
// 반환값 FALSE: "다 했으니 다음 처리기(입력 모드 되돌리기)와 원래 동작(프로그램 끝내기)을 이어서 하라"는 뜻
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
    // 0. 출력 인코딩을 이 프로그램의 문자열과 맞춘다.
    //    아래 검사에서 예외가 나도 main이 찍는 한글 메시지가 깨지지 않도록 가장 먼저 한다.
    prepareOutputEncoding();

    // 1. 검사는 콘솔 설정을 바꾸기 전에 끝낸다.
    //    생성자에서 예외가 나면 소멸자가 불리지 않으므로, 설정을 바꾼 뒤에 실패하면 되돌릴 기회가 없다.
    m_output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (m_output == nullptr || m_output == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(m_output, &info))
    {
        throw std::runtime_error("콘솔 창에서 실행해 주세요. (출력이 콘솔 창이 아닙니다)");
    }
    // 창이 80×25보다 작으면 키워 본다. Windows Terminal처럼 프로그램이 창 크기를 못 바꾸는 곳에서는
    // 끝내지 않고, present()가 "창을 키워 주세요"를 띄운 채 기다린다 (시작할 때와 플레이 중이 같은 방식)
    fitWindow();

    // 2. 끝날 때 되돌릴 값을 저장한다 (소멸자와 Ctrl+C 처리기가 쓴다)
    s_originalColor = info.wAttributes;
    CONSOLE_CURSOR_INFO cursor;
    if (GetConsoleCursorInfo(m_output, &cursor))
    {
        s_originalCursorSize = cursor.dwSize;
        s_originalCursorVisible = (cursor.bVisible != FALSE);
    }

    // 3. 설정 (여기부터는 예외를 던지지 않는다)
    SetConsoleCtrlHandler(restoreConsoleOnClose, TRUE);
    measureGlyphs();
    //    창 크기를 처음 기억하면서 커서를 숨기고(원본은 gotoxy(77, 23)으로 구석에 치웠다) 창 전체를 비운다
    //    → 실제 화면이 m_front(전부 빈칸)와 같아진다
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

    // 종료 뒤에 나오는 글자(오류 메시지, 셸 프롬프트)가 게임 화면 한가운데 찍히지 않게 커서를 맨 아래 줄로 보낸다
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
    // 창이 80×25보다 작으면 안내 문구를 띄운 채 커질 때까지 기다린다 (그동안 게임도 멈춘다)
    bool hasWaited = false;
    while (!syncWindow())
    {
        Clock::sleepMs(kResizeWaitMs);
        hasWaited = true;
    }
    if (hasWaited)
    {
        // 기다리는 동안 누른 키(Space 여러 번 등)가 창을 키운 뒤 한꺼번에 처리되지 않게 버린다
        FlushConsoleInputBuffer(GetStdHandle(STD_INPUT_HANDLE));
    }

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

bool ConsoleRenderer::syncWindow()
{
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(m_output, &info))
    {
        return true;   // 창 정보를 못 읽으면 확인 없이 그린다 (게임이 멈추지 않게)
    }
    const int width = info.srWindow.Right - info.srWindow.Left + 1;
    const int height = info.srWindow.Bottom - info.srWindow.Top + 1;
    const Point origin = {info.srWindow.Left, info.srWindow.Top};
    const bool fits = width >= kScreenWidth && height >= kScreenHeight;
    if (width == m_windowWidth && height == m_windowHeight && origin == m_origin)
    {
        return fits;   // 그대로다 (거의 모든 프레임)
    }

    // 창을 줄이거나 늘리면 콘솔이 글자를 다시 배치하거나 스크롤해서
    // 실제 화면이 m_front(우리가 기억하는 화면)와 달라진다. 바뀐 칸만 그리면 화면이 깨지므로,
    // 창을 비우고 m_front도 비워서 다음 출력 때 화면 전체를 처음부터 다시 그린다.
    m_windowWidth = width;
    m_windowHeight = height;
    m_origin = origin;
    s_bottomLeft = Point{origin.x, origin.y + kScreenHeight - 1};   // 끝날 때 커서를 보낼 곳도 창을 따라간다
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
    // 기호를 하나씩 창 왼쪽 위에 (검은 글자로, 안 보이게) 찍어 보고 커서가 몇 칸 갔는지로 폭을 잰다.
    // 같은 ■라도 Windows Terminal은 1열, 옛 콘솔 + 한글 글꼴은 2열로 그릴 수 있어서 직접 재는 게 확실하다.
    // 찍은 글자는 바로 다음 syncWindow()가 창을 비울 때 지워진다.
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(m_output, &info))
    {
        return;   // 못 재면 기본 규칙(기호 2열) 그대로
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
