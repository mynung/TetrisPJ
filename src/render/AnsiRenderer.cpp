// macOS/Linux 전용 (Windows 빌드에서는 빠진다)
#ifndef _WIN32

#include "AnsiRenderer.h"

#include <iostream>
#include <stdexcept>

#include "../common/Clock.h"

#include <sys/ioctl.h>   // 터미널 창 크기
#include <unistd.h>

// ANSI 이스케이프 문자열
// 보조 화면은 쓰지 않는다 (Ctrl+C로 끝나면 되돌릴 수 없다)
constexpr const char* kHideCursor = "\033[?25l";
constexpr const char* kShowCursor = "\033[?25h";
constexpr const char* kClearScreen = "\033[2J";
constexpr const char* kResetColor = "\033[0m";

// 창 크기를 바꾼 뒤 기다리는 시간 (ms)
constexpr int kResizeWaitMs = 100;

AnsiRenderer::AnsiRenderer()
    : m_back(kScreenWidth, kScreenHeight)
    , m_front(kScreenWidth, kScreenHeight)
{
    // 검사는 터미널 설정을 바꾸기 전에 끝낸다
    int columns = 0;
    int rows = 0;
    if (!readWindowSize(columns, rows))
    {
        throw std::runtime_error("터미널 창에서 실행해 주세요. (출력이 터미널이 아닙니다)");
    }
    if (!fitWindow())
    {
        throw std::runtime_error("터미널 창을 가로 80칸, 세로 25줄 이상으로 키운 뒤 다시 실행해 주세요.");
    }

    // 설정. 화면을 지워서 m_front(빈칸)와 맞춘다
    syncWindow();
}

AnsiRenderer::~AnsiRenderer()
{
    // 종료 뒤 글자가 화면 가운데 찍히지 않게 커서를 맨 아래로
    std::cout << moveCode(Point{0, kScreenHeight - 1}) << kResetColor << kShowCursor << '\n' << std::flush;
}

void AnsiRenderer::clear()
{
    m_back.clear();
}

void AnsiRenderer::drawText(Point pos, const std::string& text, Color color)
{
    m_back.putText(pos, text, color);
}

void AnsiRenderer::present()
{
    // 창이 80×25보다 작으면 커질 때까지 안내를 띄우고 기다린다
    while (!syncWindow())
    {
        Clock::sleepMs(kResizeWaitMs);
    }

    // 바뀐 칸을 문자열 하나에 모아 한 번에 출력한다
    std::string out;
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
                out += colorCode(next.getColor());
                currentColor = next.getColor();
                hasColor = true;
            }

            if (m_back.isWideAt(pos))
            {
                // 2열 글자는 두 칸을 먼저 비운다 (1열로 그리는 터미널 대비)
                out += moveCode(pos);
                out += "  ";
            }
            out += moveCode(pos);
            out += next.getGlyph();
        }
    }

    if (!out.empty())
    {
        std::cout << out << std::flush;
    }
    m_front = m_back;
}

bool AnsiRenderer::syncWindow()
{
    int columns = 0;
    int rows = 0;
    if (!readWindowSize(columns, rows))
    {
        return true;   // 창 크기를 못 읽으면 그냥 그린다
    }
    const bool fits = columns >= kScreenWidth && rows >= kScreenHeight;
    if (columns == m_columns && rows == m_rows)
    {
        return fits;
    }

    // 창 크기가 바뀌면 화면을 지우고 전체를 다시 그린다
    m_columns = columns;
    m_rows = rows;
    std::cout << kHideCursor << kResetColor << kClearScreen;
    m_front.clear();
    if (!fits)
    {
        std::cout << moveCode(Point{0, 0}) << colorCode(Color::Yellow) << "창을 80x25 이상으로"
                  << moveCode(Point{0, 1}) << "키워 주세요." << kResetColor;
    }
    std::cout << std::flush;
    return fits;
}

bool AnsiRenderer::readWindowSize(int& columns, int& rows)
{
    winsize size{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) != 0)
    {
        return false;
    }
    columns = size.ws_col;
    rows = size.ws_row;
    return true;
}

bool AnsiRenderer::fitWindow()
{
    int columns = 0;
    int rows = 0;
    if (!readWindowSize(columns, rows))
    {
        return false;
    }
    if (columns >= kScreenWidth && rows >= kScreenHeight)
    {
        return true;
    }

    // 창 크기 변경 요청 (무시하는 터미널도 있다)
    const int newColumns = columns < kScreenWidth ? kScreenWidth : columns;
    const int newRows = rows < kScreenHeight ? kScreenHeight : rows;
    std::cout << "\033[8;" << newRows << ';' << newColumns << 't' << std::flush;
    Clock::sleepMs(kResizeWaitMs);

    if (!readWindowSize(columns, rows))
    {
        return false;
    }
    return columns >= kScreenWidth && rows >= kScreenHeight;
}

std::string AnsiRenderer::colorCode(Color color)
{
    // Windows 색 번호와 ANSI 색 번호는 빨강, 파랑 비트가 반대다
    static constexpr int kWindowsToAnsi[8] = {0, 4, 2, 6, 1, 5, 3, 7};

    const int value = static_cast<int>(color);
    const int base = kWindowsToAnsi[value & 7];
    const bool bright = (value & 8) != 0;
    const int code = (bright ? 90 : 30) + base;
    return "\033[" + std::to_string(code) + "m";
}

std::string AnsiRenderer::moveCode(Point pos)
{
    // ANSI 좌표는 1부터, (행;열) 순서
    return "\033[" + std::to_string(pos.y + 1) + ";" + std::to_string(pos.x + 1) + "H";
}

#endif // _WIN32
