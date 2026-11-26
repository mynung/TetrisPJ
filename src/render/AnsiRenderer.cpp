// macOS·Linux 전용. Windows(Visual Studio)에서는 이 파일 전체가 빠지고 ConsoleRenderer가 쓰인다.
#ifndef _WIN32

#include "AnsiRenderer.h"

#include <iostream>
#include <stdexcept>   // std::runtime_error

#include "../common/Clock.h"

#include <sys/ioctl.h>   // ioctl, TIOCGWINSZ: 터미널 창 크기 읽기
#include <unistd.h>      // STDOUT_FILENO

// 파일 안에서만 쓰는 상수 (constexpr 전역 상수는 다른 .cpp에서 보이지 않는다)
// ANSI 이스케이프 문자열. ESC(\033) + '[' 로 시작한다
// 보조 화면("\033[?1049h")은 쓰지 않는다: Ctrl+C로 끝내면 win_compat.h가 _exit로 바로 종료해
// 소멸자가 불리지 않으므로, 터미널이 보조 화면에 갇힌 채로 남는다.
constexpr const char* kHideCursor = "\033[?25l";
constexpr const char* kShowCursor = "\033[?25h";
constexpr const char* kClearScreen = "\033[2J";
constexpr const char* kResetColor = "\033[0m";

// 창 크기 변경을 요청한 뒤 터미널이 반영할 때까지 기다리는 시간 (ms)
constexpr int kResizeWaitMs = 100;

AnsiRenderer::AnsiRenderer()
    : m_back(kScreenWidth, kScreenHeight)
    , m_front(kScreenWidth, kScreenHeight)
{
    // 1. 검사는 터미널 설정을 바꾸기 전에 끝낸다 (ConsoleRenderer와 같은 이유: 생성자에서 예외가 나면 소멸자가 불리지 않는다)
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

    // 2. 설정 (여기부터는 예외를 던지지 않는다)
    //    창 크기를 처음 기억하면서 화면을 모두 지운다 → 실제 화면이 m_front(전부 빈칸)와 같아진다
    syncWindow();
}

AnsiRenderer::~AnsiRenderer()
{
    // 종료 뒤에 나오는 글자(오류 메시지, 셸 프롬프트)가 게임 화면 한가운데 찍히지 않게 커서를 맨 아래 줄로 보낸다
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
    // 창이 80×25보다 작으면 안내 문구를 띄운 채 커질 때까지 기다린다 (그동안 게임도 멈춘다)
    while (!syncWindow())
    {
        Clock::sleepMs(kResizeWaitMs);
    }

    // 바뀐 칸의 출력을 문자열 하나에 모아 두었다가 한 번에 내보낸다 → 한 프레임이 중간에 끊겨 보이지 않는다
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
                continue;   // 2열 글자의 오른쪽 절반(왼쪽 칸과 함께 출력), 또는 지금 화면과 같은 칸
            }

            if (!hasColor || next.getColor() != currentColor)
            {
                out += colorCode(next.getColor());
                currentColor = next.getColor();
                hasColor = true;
            }

            if (m_back.isWideAt(pos))
            {
                // 2열 글자는 두 칸을 먼저 비운다.
                // macOS 터미널은 ■ 같은 글자를 1열로 그리기도 해서, 오른쪽 칸에 이전 글자가 남지 않게 한다.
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
    m_front = m_back;   // 이제 터미널에 보이는 화면 = m_back
}

bool AnsiRenderer::syncWindow()
{
    int columns = 0;
    int rows = 0;
    if (!readWindowSize(columns, rows))
    {
        return true;   // 창 크기를 못 읽으면 확인 없이 그린다 (게임이 멈추지 않게)
    }
    const bool fits = columns >= kScreenWidth && rows >= kScreenHeight;
    if (columns == m_columns && rows == m_rows)
    {
        return fits;   // 그대로다 (거의 모든 프레임)
    }

    // 창 크기가 바뀌면 터미널이 글자를 다시 배치해서 실제 화면이 m_front와 달라진다.
    // 화면을 지우고 m_front도 비워서 다음 출력 때 전체를 다시 그린다. (ConsoleRenderer와 같은 이유)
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
        return true;   // 이미 충분히 크다
    }

    // 창 크기 변경 요청 "\033[8;행;열t". macOS 기본 터미널(80×24)은 받아 주지만, 무시하는 터미널도 있다
    const int newColumns = columns < kScreenWidth ? kScreenWidth : columns;
    const int newRows = rows < kScreenHeight ? kScreenHeight : rows;
    std::cout << "\033[8;" << newRows << ';' << newColumns << 't' << std::flush;
    Clock::sleepMs(kResizeWaitMs);

    // 정말 커졌는지 다시 확인한다
    if (!readWindowSize(columns, rows))
    {
        return false;
    }
    return columns >= kScreenWidth && rows >= kScreenHeight;
}

std::string AnsiRenderer::colorCode(Color color)
{
    // Windows 콘솔 색 번호는 비트 1 = 파랑, 2 = 초록, 4 = 빨강, 8 = 밝게.
    // ANSI 색 번호는 1 = 빨강, 2 = 초록, 4 = 파랑이라 빨강·파랑 자리를 바꿔 준다.
    static constexpr int kWindowsToAnsi[8] = {0, 4, 2, 6, 1, 5, 3, 7};

    const int value = static_cast<int>(color);
    const int base = kWindowsToAnsi[value & 7];
    const bool bright = (value & 8) != 0;
    const int code = (bright ? 90 : 30) + base;   // 30~37: 기본 글자색, 90~97: 밝은 글자색
    return "\033[" + std::to_string(code) + "m";
}

std::string AnsiRenderer::moveCode(Point pos)
{
    // ANSI 좌표는 1부터 시작하고 (행;열) 순서다
    return "\033[" + std::to_string(pos.y + 1) + ";" + std::to_string(pos.x + 1) + "H";
}

#endif // _WIN32
