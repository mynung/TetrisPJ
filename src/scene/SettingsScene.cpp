#include "SettingsScene.h"

#include <array>
#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

constexpr int kItemCount = 3;   // 효과음, 시연 모드, 돌아가기
constexpr int kSoundItem = 0;
constexpr int kDemoItem = 1;
constexpr int kListX = 24;
constexpr int kListTop = 8;

static std::string onOff(bool isOn)
{
    return isOn ? "[ 켜짐 ]" : "[ 꺼짐 ]";
}

SettingsScene::SettingsScene(GameContext& context)
    : m_context(context)
    , m_cursor(kItemCount)
{
}

SceneResult SettingsScene::update(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_cursor.moveUp();
            m_context.sound().play(Sfx::Select);
            break;
        case Command::Down:
            m_cursor.moveDown();
            m_context.sound().play(Sfx::Select);
            break;
        case Command::Left:
        case Command::Right:
        case Command::Confirm:
            if (m_cursor.isLast())   // 돌아가기
            {
                if (command == Command::Confirm)
                {
                    m_context.sound().play(Sfx::Select);
                    return SceneResult::Back;
                }
                break;
            }
            toggle();
            break;
        case Command::Cancel:
            return SceneResult::Back;
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void SettingsScene::toggle()
{
    if (m_cursor.index() == kSoundItem)
    {
        m_context.sound().setEnabled(!m_context.sound().isEnabled());
    }
    else if (m_cursor.index() == kDemoItem)
    {
        m_context.setDemoMode(!m_context.isDemoMode());   // 근무 기록 초기화는 GameContext가 함께 한다
    }
    m_context.sound().play(Sfx::Select);   // 효과음을 켰을 때 바로 들려서 확인할 수 있다
}

void SettingsScene::render(Renderer& renderer) const
{
    renderer.drawCentered(3, "설정", Color::Yellow);

    const std::array<std::string, kItemCount> labels = {
        TextUtil::padRight("효과음", 14) + onOff(m_context.sound().isEnabled()),
        TextUtil::padRight("시연 모드", 14) + onOff(m_context.isDemoMode()),
        "돌아가기",
    };
    for (int i = 0; i < kItemCount; ++i)
    {
        const bool isSelected = i == m_cursor.index();
        renderer.drawText(Point{kListX, kListTop + i * 2}, std::string(isSelected ? "> " : "  ") + labels[static_cast<std::size_t>(i)],
                          isSelected ? Color::Yellow : Color::Gray);
    }

    // 고른 항목 설명
    if (m_cursor.index() == kSoundItem)
    {
        renderer.drawCentered(16, "박스 고정·출고·파손 같은 효과음을 켜고 끈다.", Color::Gray);
    }
    else if (m_cursor.index() == kDemoItem)
    {
        renderer.drawCentered(16, "모든 근무일이 열리고, 플레이 중 C 즉시 클리어 · F 즉시 실패,", Color::Gray);
        renderer.drawCentered(17, "숫자 키로 다음 박스 고르기 · 기믹 바로 부르기를 쓸 수 있다.", Color::Gray);
        renderer.drawCentered(18, "켜고 끌 때 근무 기록이 처음으로 돌아가고, 시연 판은 랭킹에 남지 않는다.", Color::DarkGray);
    }

    renderer.drawCentered(23, "↑↓ 선택    Enter·←→ 바꾸기    Esc 타이틀로", Color::DarkGray);
}
