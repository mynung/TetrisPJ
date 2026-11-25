#include "TitleScene.h"

#include <algorithm>
#include <random>
#include <string>
#include <string_view>

#include "../input/InputHandler.h"   // Scene.h는 전방 선언만 하므로, poll()을 부르려면 실제 정의가 필요하다
#include "../render/Renderer.h"      // drawText()도 마찬가지
#include "../render/TextUtil.h"

namespace
{
    using std::chrono::milliseconds;

    // 원본 show_logo()의 로고. 화면 데이터와 그리는 코드를 분리해 두면 로고만 바꾸기 쉽다.
    constexpr std::array<std::string_view, 7> kLogo{
        "┏━━━━━━━━━━━━━━━━━━━━━━━┓",
        "┃◆◆◆  ◆◆◆  ◆◆◆   ◆◆     ◆   ◆◆◆ ┃",
        "┃  ◆    ◆        ◆     ◆ ◆    ◆   ◆     ┃",
        "┃  ◆    ◆◆◆    ◆     ◆◆     ◆     ◆   ┃",
        "┃  ◆    ◆        ◆     ◆ ◆    ◆       ◆ ┃",
        "┃  ◆    ◆◆◆    ◆     ◆  ◆   ◆   ◆◆◆ ┃",
        "┗━━━━━━━━━━━━━━━━━━━━━━━┛",
    };
    constexpr Point kLogoPos{15, 3};   // 원본은 gotoxy(13, 3). 로고 폭 50열을 80열 화면 가운데에 둔다
    constexpr int kScreenWidth = 80;

    constexpr std::array<std::string_view, 3> kMenuItems{ "게임 시작", "게임 설명", "종료" };
    constexpr std::array<SceneResult, 3> kMenuResults{ SceneResult::Finished, SceneResult::ShowHowTo, SceneResult::Quit };
    constexpr int kMenuTop = 13;
    
    constexpr milliseconds kLineRevealInterval{100};   // 원본: 로고 한 줄마다 Sleep(100)
    constexpr milliseconds kShuffleInterval{600};      // 기획안: 장식 박스는 0.6초마다 바뀜
    constexpr int kDecorationTop = 17;
    constexpr std::array<int, 4> kDecorationX{14, 30, 46, 62};

    void drawCentered(Renderer& renderer, int y, std::string_view s, Color color)
    {
        renderer.drawText(Point{text::centerX(s, 0, kScreenWidth), y}, s, color);
    }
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
    m_elapsed = milliseconds{0};
    m_sinceShuffle = milliseconds{0};
}

SceneResult TitleScene::update(InputHandler& input)
{
    const milliseconds dt = m_timer.tick();
    m_elapsed += dt;
    m_sinceShuffle += dt;
    if (m_sinceShuffle >= kShuffleInterval)
    {
        m_sinceShuffle -= kShuffleInterval;
        shuffleDecorations();
    }

    // 원본은 로고 출력이 끝난 뒤에만 키를 받았지만, 여기서는 애니메이션 중에도 바로 고를 수 있게 한다.
    const int count = static_cast<int>(kMenuItems.size());
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_menuIndex = (m_menuIndex + count - 1) % count;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Down:
            m_menuIndex = (m_menuIndex + 1) % count;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Confirm:
            m_context.sound.play(Sfx::Select);
            return kMenuResults[static_cast<std::size_t>(m_menuIndex)];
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
    drawCentered(renderer, 1, "그린조아물류 야간조", Color::Yellow);

    // 지난 시간으로 "보여야 할 줄 수"를 계산한다. 첫 줄은 바로, 이후 100ms마다 한 줄씩.
    // 매 프레임 +1 하는 방식이 아니라 시간으로 계산하므로 프레임 간격이 바뀌어도 속도가 같다.
    const auto revealed = std::min(static_cast<std::size_t>(m_elapsed / kLineRevealInterval) + 1, kLogo.size());
    for (std::size_t i = 0; i < revealed; ++i)
    {
        renderer.drawText(Point{kLogoPos.x, kLogoPos.y + static_cast<int>(i)}, kLogo[i], Color::Gray);
    }
    if (revealed < kLogo.size())
    {
        return;   // 로고가 다 나온 뒤에 나머지를 보여준다
    }

    drawCentered(renderer, 11, "[ 상 하 차   테 트 리 스 ]", Color::White);

    for (std::size_t i = 0; i < kMenuItems.size(); ++i)
    {
        const bool selected = static_cast<int>(i) == m_menuIndex;
        const std::string item = (selected ? "> " : "  ") + std::string(kMenuItems[i]);
        renderer.drawText(Point{34, kMenuTop + static_cast<int>(i)}, item, selected ? Color::Yellow : Color::Gray);
    }

    // 장식 박스 (원본: show_cur_block(rand() % 7, rand() % 4, ...) × 4)
    for (std::size_t i = 0; i < m_decorations.size(); ++i)
    {
        const Decoration& deco = m_decorations[i];
        const Point origin{kDecorationX[i], kDecorationTop};
        for (Point offset : shape::cells(deco.shape, deco.rotation))
        {
            renderer.drawCell(origin, offset, "■", shape::color(deco.shape));
        }
    }

    drawCentered(renderer, 23, "↑↓ 선택    Enter 확인    Esc 종료", Color::DarkGray);
}

void TitleScene::shuffleDecorations()
{
    std::uniform_int_distribution<int> pickShape(0, kShapeCount - 1);
    std::uniform_int_distribution<int> pickRotation(0, kRotationCount - 1);
    for (Decoration& deco : m_decorations)
    {
        deco.shape = shape::fromIndex(pickShape(m_context.rng));
        deco.rotation = pickRotation(m_context.rng);
    }
}
