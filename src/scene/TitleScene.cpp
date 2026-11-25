#include "TitleScene.h"

#include <cstdlib>   // rand
#include <string>

#include "../input/InputHandler.h"   // Scene.h는 전방 선언만 하므로, poll()을 부르려면 실제 정의가 필요하다
#include "../render/Renderer.h"      // drawText()도 마찬가지
#include "../render/TextUtil.h"

// 원본 show_logo()의 로고. 화면 데이터와 그리는 코드를 분리해 두면 로고만 바꾸기 쉽다.
static const char* const kLogo[] = {
    "┏━━━━━━━━━━━━━━━━━━━━━━━┓",
    "┃◆◆◆  ◆◆◆  ◆◆◆   ◆◆     ◆   ◆◆◆ ┃",
    "┃  ◆    ◆        ◆     ◆ ◆    ◆   ◆     ┃",
    "┃  ◆    ◆◆◆    ◆     ◆◆     ◆     ◆   ┃",
    "┃  ◆    ◆        ◆     ◆ ◆    ◆       ◆ ┃",
    "┃  ◆    ◆◆◆    ◆     ◆  ◆   ◆   ◆◆◆ ┃",
    "┗━━━━━━━━━━━━━━━━━━━━━━━┛",
};
static const int kLogoLines = 7;
static const Point kLogoPos = {15, 3};   // 원본은 gotoxy(13, 3). 로고 폭 50열을 80열 화면 가운데에 둔다
static const int kScreenWidth = 80;

static const char* const kMenuItems[] = {"게임 시작", "종료"};
static const int kMenuCount = 2;
static const int kMenuTop = 14;

static const int kLineRevealMs = 100;   // 원본: 로고 한 줄마다 Sleep(100)
static const int kShuffleMs = 600;      // 기획안: 장식 박스는 0.6초마다 바뀜
static const int kDecorationTop = 17;
static const int kDecorationX[] = {14, 30, 46, 62};

static void drawCentered(Renderer& renderer, int y, const std::string& text, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(text, 0, kScreenWidth), y}, text, color);
}

TitleScene::TitleScene(GameContext& context)
    : m_context(context)
{
    shuffleDecorations();
}

void TitleScene::onEnter()
{
    // 생성자가 아니라 onEnter에서 시작하는 이유: 객체를 만든 시점과 화면에 나타나는 시점이 다를 수 있다
    m_timer.reset();
    m_elapsedMs = 0;
    m_sinceShuffleMs = 0;
}

SceneResult TitleScene::update(InputHandler& input)
{
    const int dtMs = m_timer.tick();
    m_elapsedMs += dtMs;
    m_sinceShuffleMs += dtMs;
    if (m_sinceShuffleMs >= kShuffleMs)
    {
        m_sinceShuffleMs = 0;
        shuffleDecorations();
    }

    // 원본은 로고 출력이 끝난 뒤에만 키를 받았지만, 여기서는 애니메이션 중에도 바로 고를 수 있게 한다.
    Command command = input.poll();
    while (command != Command::None)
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
            return m_menuIndex == 0 ? SceneResult::Finished : SceneResult::Quit;
        case Command::Cancel:
            return SceneResult::Quit;   // 타이틀에서 Esc = 종료
        default:
            break;
        }
        command = input.poll();
    }
    return SceneResult::Ongoing;
}

void TitleScene::render(Renderer& renderer) const
{
    drawCentered(renderer, 1, "그린조아물류 야간조", Color::Yellow);

    // 지난 시간으로 "보여야 할 줄 수"를 계산한다. 첫 줄은 바로, 이후 100ms마다 한 줄씩.
    // 매 프레임 +1 하는 방식이 아니라 시간으로 계산하므로 프레임 간격이 바뀌어도 속도가 같다.
    int revealed = m_elapsedMs / kLineRevealMs + 1;
    if (revealed > kLogoLines)
    {
        revealed = kLogoLines;
    }
    for (int i = 0; i < revealed; ++i)
    {
        renderer.drawText(Point{kLogoPos.x, kLogoPos.y + i}, kLogo[i], Color::Gray);
    }
    if (revealed < kLogoLines)
    {
        return;   // 로고가 다 나온 뒤에 나머지를 보여준다
    }

    drawCentered(renderer, 11, "[ 상 하 차   테 트 리 스 ]", Color::White);

    for (int i = 0; i < kMenuCount; ++i)
    {
        const bool isSelected = i == m_menuIndex;
        const std::string item = std::string(isSelected ? "> " : "  ") + kMenuItems[i];
        renderer.drawText(Point{34, kMenuTop + i}, item, isSelected ? Color::Yellow : Color::Gray);
    }

    // 장식 박스 (원본: show_cur_block(rand() % 7, rand() % 4, ...) × 4)
    for (int i = 0; i < kDecorationCount; ++i)
    {
        const Decoration& deco = m_decorations[i];
        const Point origin = {kDecorationX[i], kDecorationTop};
        for (const Point& offset : ShapeTable::cells(deco.shape, deco.rotation))
        {
            renderer.drawCell(origin, offset, "■", ShapeTable::color(deco.shape));
        }
    }

    drawCentered(renderer, 23, "↑↓ 선택    Enter 확인    Esc 종료", Color::DarkGray);
}

void TitleScene::shuffleDecorations()
{
    for (Decoration& deco : m_decorations)
    {
        deco.shape = static_cast<ShapeType>(rand() % kShapeCount);
        deco.rotation = rand() % kRotationCount;
    }
}
