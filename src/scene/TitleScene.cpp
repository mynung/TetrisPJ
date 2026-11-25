#include "TitleScene.h"

#include <string>

#include "../board/Cell.h"
#include "../input/InputHandler.h"   // Scene.h는 전방 선언만 하므로, poll()을 부르려면 실제 정의가 필요하다
#include "../render/Renderer.h"      // drawText()도 마찬가지
#include "../render/TextUtil.h"

static const int kScreenWidth = 80;

// ---- "상하차" 로고: 박스(■)를 쌓아 만든 글자. '#' = 박스 한 칸 (화면 2열) ----
// 화면 데이터와 그리는 코드를 분리해 두면 로고만 바꾸기 쉽다.
static const int kLogoRows = 8;
static const int kGlyphColumns = 10;
static const int kGlyphCount = 3;
static const char* const kLogo[kGlyphCount][kLogoRows] = {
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
static const Color kGlyphColors[kGlyphCount] = {Color::Yellow, Color::DarkYellow, Color::Yellow};
static const int kGlyphGap = 2;                                   // 글자 사이 칸 수
static const Point kLogoPos = {6, 3};                             // 로고 폭 (10×3 + 2×2)칸 × 2열 = 68열
static const int kLineRevealMs = 100;                             // 원본: 로고 한 줄마다 Sleep(100)

// ---- 메뉴 ----
static const char* const kMenuItems[] = {"근무 시작", "게임 설명", "일당 랭킹", "설정", "종료"};
static const int kMenuCount = 5;
static const int kMenuX = 35;
static const int kMenuTop = 13;

// ---- 컨베이어와 트럭 (ASCII만 써서 어떤 터미널에서도 폭이 같다) ----
static const char* const kTruck[] = {
    "         _________________",
    "   ____/|                 |",
    "  /  _| |    GREENJOA     |",
    " |__|_|_|_________________|",
    "    (@)       (@)    (@)",
};
static const int kTruckLines = 5;
static const Point kTruckPos = {1, 16};
static const int kBeltLeft = 28;      // 컨베이어가 트럭 짐칸 문에 닿는 곳
static const int kBeltRight = 78;
static const int kBoxRowY = 18;       // 컨베이어 위 박스 줄 (짐칸 안쪽 높이와 같다)
static const int kBeltY = 19;
static const int kBeltStepMs = 120;   // 컨베이어가 한 칸 움직이는 시간
static const int kBoxSpacing = 10;    // 박스 사이 간격 (화면 열)
static const int kBoxWidth = 4;       // "[■]"

static void drawCentered(Renderer& renderer, int y, const std::string& text, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(text, 0, kScreenWidth), y}, text, color);
}

TitleScene::TitleScene(GameContext& context)
    : m_context(context)
{
}

void TitleScene::onEnter()
{
    // 생성자가 아니라 onEnter에서 시작하는 이유: 객체를 만든 시점과 화면에 나타나는 시점이 다를 수 있다
    m_timer.reset();
    m_elapsedMs = 0;
}

SceneResult TitleScene::update(InputHandler& input)
{
    m_elapsedMs += m_timer.tick();

    // 원본은 로고 출력이 끝난 뒤에만 키를 받았지만, 여기서는 애니메이션 중에도 바로 고를 수 있게 한다.
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_menuIndex = (m_menuIndex + kMenuCount - 1) % kMenuCount;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Down:
            m_menuIndex = (m_menuIndex + 1) % kMenuCount;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Confirm:
            m_context.sound.play(Sfx::Select);
            switch (m_menuIndex)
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
            return SceneResult::Quit;   // 타이틀에서 Esc = 종료
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void TitleScene::render(Renderer& renderer) const
{
    drawCentered(renderer, 1, "그린조아물류 한빛허브  ·  야간 상하차", Color::Gray);
    drawLogo(renderer);
    drawConveyor(renderer);

    // 로고가 다 나온 뒤에 메뉴를 보여준다
    if (m_elapsedMs / kLineRevealMs + 1 < kLogoRows)
    {
        return;
    }
    drawCentered(renderer, 11, "[ 내려오는 박스를 트럭에 빈틈없이 쌓아라 ]", Color::White);
    for (int i = 0; i < kMenuCount; ++i)
    {
        const bool isSelected = i == m_menuIndex;
        const std::string item = std::string(isSelected ? "> " : "  ") + kMenuItems[i];
        renderer.drawText(Point{kMenuX, kMenuTop + i}, item, isSelected ? Color::Yellow : Color::Gray);
    }
    drawCentered(renderer, 23, "↑↓ 선택    Enter 확인    Esc 종료", Color::DarkGray);
}

void TitleScene::drawLogo(Renderer& renderer) const
{
    // 지난 시간으로 "보여야 할 줄 수"를 계산한다. 첫 줄은 바로, 이후 100ms마다 한 줄씩.
    // 매 프레임 +1 하는 방식이 아니라 시간으로 계산하므로 프레임 간격이 바뀌어도 속도가 같다.
    int revealed = m_elapsedMs / kLineRevealMs + 1;
    if (revealed > kLogoRows)
    {
        revealed = kLogoRows;
    }
    // 아래 줄부터 나타난다: 박스가 바닥부터 쌓이는 느낌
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

    // 컨베이어 벨트: 롤러(o)가 왼쪽(트럭 쪽)으로 흘러간다
    std::string belt;
    for (int x = kBeltLeft; x < kBeltRight; ++x)
    {
        belt += (x + step) % 4 == 0 ? 'o' : '=';
    }
    renderer.drawText(Point{kBeltLeft, kBeltY}, belt, Color::DarkGray);

    // 벨트 위 박스들: 오른쪽에서 들어와 왼쪽 트럭 짐칸으로 들어간다. 종류마다 글자·색이 다르다
    const CellKind kinds[] = {CellKind::Normal, CellKind::Fragile, CellKind::Frozen, CellKind::Heavy, CellKind::Normal};
    const Color colors[] = {Color::Yellow, Color::DarkRed, Color::DarkSkyBlue, Color::DarkYellow, Color::Green};
    const int boxCount = beltLength / kBoxSpacing;
    for (int i = 0; i < boxCount; ++i)
    {
        const int offset = ((i * kBoxSpacing - step) % beltLength + beltLength) % beltLength;
        const int x = kBeltLeft + offset;
        if (x + kBoxWidth > kBeltRight)
        {
            continue;   // 오른쪽 끝에 반쯤 걸친 박스는 그리지 않는다
        }
        renderer.drawText(Point{x, kBoxRowY}, "[", Color::DarkGray);
        renderer.drawText(Point{x + 1, kBoxRowY}, glyphOf(kinds[i % 5]), colors[i % 5]);
        renderer.drawText(Point{x + 3, kBoxRowY}, "]", Color::DarkGray);
    }

    for (int i = 0; i < kTruckLines; ++i)
    {
        renderer.drawText(Point{kTruckPos.x, kTruckPos.y + i}, kTruck[i], Color::Gray);
    }
}
