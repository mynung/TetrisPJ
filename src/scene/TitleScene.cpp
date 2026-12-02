#include "TitleScene.h"

#include <array>
#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"

// ---- "상하차" 로고 ('#' = 박스 한 칸) ----
constexpr int kLogoRows = 8;
constexpr int kGlyphColumns = 10;
constexpr int kGlyphCount = 3;
constexpr const char* kLogo[kGlyphCount][kLogoRows] = {
    {   // 상
        "...#....#.",
        "..#.#...#.",
        ".#...#..##",
        "#.....#.#.",
        "........#.",
        "...####...",
        "..#....#..",
        "...####...",
    },
    {   // 하
        "...##...#.",
        ".######.#.",
        "........##",
        "..####..#.",
        ".#....#.#.",
        "..####..#.",
        "........#.",
        "........#.",
    },
    {   // 차
        "...#....#.",
        ".######.#.",
        "...#....##",
        "..#.#...#.",
        ".#...#..#.",
        "#.....#.#.",
        "........#.",
        "........#.",
    },
};
constexpr Color kGlyphColors[kGlyphCount] = {Color::Yellow, Color::DarkYellow, Color::Yellow};
constexpr int kGlyphGap = 2;                // 글자 사이 칸 수
constexpr Point kLogoPos = {6, 3};          // 로고 폭 68열
constexpr int kLineRevealMs = 100;          // 로고가 한 줄씩 나타나는 간격

// ---- 메뉴 ----
constexpr std::array<const char*, 5> kMenuItems = {"근무 시작", "게임 설명", "일당 랭킹", "설정", "종료"};   // [12주]
constexpr int kMenuX = 35;
constexpr int kMenuTop = 13;

// ---- 컨베이어와 트럭 ----
// 트럭 그림은 ASCII만 써서 폭이 같다
constexpr std::array<const char*, 5> kTruck = {
    "         _________________",
    "   ____/|                 |",
    "  /  _| |    GREENJOA     |",
    " |__|_|_|_________________|",
    "    (@)       (@)    (@)",
};
constexpr Point kTruckPos = {1, 16};
constexpr int kBeltLeft = 28;      // 컨베이어가 트럭 짐칸 문에 닿는 곳
constexpr int kBeltRight = 78;
constexpr int kBoxRowY = 18;       // 컨베이어 위 박스 줄
constexpr int kBeltY = 19;
constexpr int kBeltStepMs = 120;   // 컨베이어가 한 칸 움직이는 시간
constexpr int kBoxSpacing = 10;    // 박스 사이 간격 (화면 열)
constexpr int kBoxWidth = 4;       // "[■]"

// 벨트 위 박스들 (종류마다 글자, 색이 다르다)
constexpr std::array<const char*, 5> kBeltGlyphs = {"■", "▣", "▤", "▩", "■"};
constexpr std::array<Color, 5> kBeltColors = {Color::Yellow, Color::DarkRed, Color::DarkSkyBlue, Color::DarkYellow, Color::Green};

TitleScene::TitleScene(GameContext& context)
    : m_context(context)
    , m_menu(static_cast<int>(kMenuItems.size()))
{
}

void TitleScene::onEnter()
{
    m_timer.reset();
    m_elapsedMs = 0;
}

SceneResult TitleScene::update(InputHandler& input)
{
    m_elapsedMs += m_timer.tick();

    // 로고가 나오는 중에도 메뉴를 고를 수 있다
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_menu.moveUp();
            m_context.sound().play(Sfx::Select);
            break;
        case Command::Down:
            m_menu.moveDown();
            m_context.sound().play(Sfx::Select);
            break;
        case Command::Confirm:
            m_context.sound().play(Sfx::Select);
            switch (m_menu.index())   // kMenuItems 순서
            {
            case 0:
                return SceneResult::Finished;      // 근무 시작 → 근무일 선택
            case 1:
                return SceneResult::ShowHelp;
            case 2:
                return SceneResult::ShowRanking;
            case 3:
                return SceneResult::ShowSettings;
            default:
                return SceneResult::Quit;
            }
        case Command::Cancel:
            // Esc는 [종료]로 커서만 옮긴다 (Esc 연타로 꺼지지 않게)
            m_menu.select(m_menu.count() - 1);
            m_context.sound().play(Sfx::Select);
            break;
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void TitleScene::render(Renderer& renderer) const
{
    renderer.drawCentered(1, "그린조아물류 한빛허브  ·  야간 상하차", Color::Gray);
    drawLogo(renderer);
    drawConveyor(renderer);

    renderer.drawCentered(11, "[ 내려오는 박스를 트럭에 빈틈없이 쌓아라 ]", Color::White);
    for (int i = 0; i < m_menu.count(); ++i)
    {
        const bool isSelected = i == m_menu.index();
        const std::string item = std::string(isSelected ? "> " : "  ") + kMenuItems[static_cast<std::size_t>(i)];
        renderer.drawText(Point{kMenuX, kMenuTop + i}, item, isSelected ? Color::Yellow : Color::Gray);
    }
    renderer.drawCentered(23, "↑↓ 선택    Enter 확인    Esc 종료로 이동", Color::DarkGray);
}

void TitleScene::drawLogo(Renderer& renderer) const
{
    // 지난 시간으로 보여야 할 줄 수를 계산한다 (첫 줄은 바로, 이후 100ms마다)
    int revealed = m_elapsedMs / kLineRevealMs + 1;
    if (revealed > kLogoRows)
    {
        revealed = kLogoRows;
    }
    // 아래 줄부터 나타난다
    for (int row = kLogoRows - revealed; row < kLogoRows; ++row)
    {
        for (int glyph = 0; glyph < kGlyphCount; ++glyph)
        {
            const Point origin = {kLogoPos.x + glyph * (kGlyphColumns + kGlyphGap) * Renderer::kCellWidth, kLogoPos.y};
            for (int column = 0; column < kGlyphColumns; ++column)
            {
                if (kLogo[glyph][row][column] == '#')
                {
                    renderer.drawCell(origin, Point{column, row}, "■", kGlyphColors[glyph]);
                }
            }
        }
    }
}

void TitleScene::drawConveyor(Renderer& renderer) const
{
    const int step = m_elapsedMs / kBeltStepMs;
    const int beltLength = kBeltRight - kBeltLeft;

    // 컨베이어 벨트 (롤러가 트럭 쪽으로 흐른다)
    std::string belt;
    for (int x = kBeltLeft; x < kBeltRight; ++x)
    {
        belt += (x + step) % 4 == 0 ? 'o' : '=';
    }
    renderer.drawText(Point{kBeltLeft, kBeltY}, belt, Color::DarkGray);

    // 벨트 위 박스들 (오른쪽에서 트럭 짐칸으로)
    const int boxCount = beltLength / kBoxSpacing;
    for (int i = 0; i < boxCount; ++i)
    {
        const int offset = ((i * kBoxSpacing - step) % beltLength + beltLength) % beltLength;
        const int x = kBeltLeft + offset;
        if (x + kBoxWidth > kBeltRight)
        {
            continue;   // 오른쪽 끝에 반쯤 걸친 박스는 그리지 않는다
        }
        const std::size_t kind = static_cast<std::size_t>(i) % kBeltGlyphs.size();
        renderer.drawText(Point{x, kBoxRowY}, "[", Color::DarkGray);
        renderer.drawBlock(Point{x + 1, kBoxRowY}, kBeltGlyphs[kind], kBeltColors[kind]);
        renderer.drawText(Point{x + 3, kBoxRowY}, "]", Color::DarkGray);
    }

    for (int i = 0; i < static_cast<int>(kTruck.size()); ++i)
    {
        renderer.drawText(Point{kTruckPos.x, kTruckPos.y + i}, kTruck[static_cast<std::size_t>(i)], Color::Gray);
    }
}
