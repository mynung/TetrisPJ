#include "TitleScene.h"

#include <algorithm>
#include <array>
#include <string_view>

#include "../common/GameTypes.h"

namespace
{
    // 원본 show_logo()의 로고. 화면 데이터와 그리는 코드를 분리해 두면 로고만 바꾸기 쉽다.
    // (스토리 버전 타이틀로 바꿀 때 이 배열과 위치 상수만 수정하면 된다)
    constexpr std::array<std::string_view, 7> kLogo{
        "┏━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓",
        "┃◆◆◆  ◆◆◆  ◆◆◆   ◆◆     ◆   ◆◆◆ ┃",
        "┃  ◆    ◆        ◆     ◆ ◆    ◆   ◆     ┃",
        "┃  ◆    ◆◆◆    ◆     ◆◆     ◆     ◆   ┃",
        "┃  ◆    ◆        ◆     ◆ ◆    ◆       ◆ ┃",
        "┃  ◆    ◆◆◆    ◆     ◆  ◆   ◆   ◆◆◆ ┃",
        "┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛",
    };
    constexpr Point kLogoPos{ 13, 3 };                 // 원본 gotoxy(13, 3)

    constexpr std::string_view kPrompt = "Please Press Any Key~!";
    constexpr Point kPromptPos{ 28, 20 };              // 원본 gotoxy(28, 20)

    // 원본: 로고 한 줄마다 Sleep(100), 장식 박스는 Sleep(30) × 40회마다 교체
    constexpr std::chrono::milliseconds kLineRevealInterval{ 100 };
    constexpr std::chrono::milliseconds kBoxShuffleInterval{ 30 * 40 };
}

void TitleScene::onEnter(Renderer& /*renderer*/)
{
    // 로고는 한 줄씩 등장하므로 여기서 한꺼번에 그리지 않는다. 시작 시각만 기록한다.
    // (생성자가 아니라 onEnter에서 기록하는 이유: 객체 생성 시점과 화면에 나타나는 시점이 다를 수 있다)
    m_enteredAt = Clock::now();
    m_lastBoxShuffle = m_enteredAt;
    m_needsBoxShuffle = true;  // 첫 프레임에 장식 박스를 한 번 그린다
}

SceneId TitleScene::update(InputHandler& input)
{
    const Clock::time_point now = Clock::now();

    // 지난 시간으로 "보여야 할 줄 수"를 계산한다. 첫 줄은 바로, 이후 100ms마다 한 줄씩.
    // 매 프레임 +1 하는 방식이 아니라 시간으로 계산하므로 프레임 간격이 바뀌어도 속도가 같다.
    const auto linesByTime = static_cast<std::size_t>((now - m_enteredAt) / kLineRevealInterval) + 1;
    m_revealedLines = std::min(linesByTime, kLogo.size());

    if (now - m_lastBoxShuffle >= kBoxShuffleInterval)
    {
        m_lastBoxShuffle = now;
        m_needsBoxShuffle = true;
    }

    // TODO(B): InputHandler 인터페이스가 확정되면 연결
    //   if (input.poll() != Command::None) { return SceneId::Play; }
    // 원본은 로고 출력이 끝난 뒤에만 키를 받았지만, 여기서는 애니메이션 중에도 바로 넘길 수 있게 한다.
    (void)input;

    return SceneId::Stay;
}

void TitleScene::render(Renderer& renderer)
{
    while (m_drawnLines < m_revealedLines)
    {
        // TODO(B): Renderer 인터페이스가 확정되면 연결
        //   renderer.drawText({ kLogoPos.x, kLogoPos.y + static_cast<int>(m_drawnLines) }, kLogo[m_drawnLines], Color::Gray);
        ++m_drawnLines;
    }

    // 원본처럼 로고가 다 나온 뒤에 안내 문구를 한 번만 출력한다.
    if (!m_isPromptDrawn && m_drawnLines == kLogo.size())
    {
        // TODO(B): renderer.drawText(kPromptPos, kPrompt, Color::Gray);
        m_isPromptDrawn = true;
    }

    if (m_needsBoxShuffle)
    {
        // TODO(A, B): 원본 show_cur_block(rand() % 7, rand() % 4, ...) × 4
        //   장식 영역(콘솔 y 14~18)을 지우고 랜덤 모양 박스 4개를 그린다.
        //   BoxFactory(A)로 랜덤 박스를 만들고, Renderer(B)의 박스 그리기 함수로 출력하면 된다.
        m_needsBoxShuffle = false;
    }

    (void)renderer;
    (void)kPromptPos;
    (void)kPrompt;
    (void)kLogoPos;
}
