#include "SettingsScene.h"

#include <string>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

static const int kScreenWidth = 80;
static const int kItemCount = 3;
static const int kListX = 24;
static const int kListTop = 8;

static void drawCentered(Renderer& renderer, int y, const std::string& text, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(text, 0, kScreenWidth), y}, text, color);
}

static std::string onOff(bool isOn)
{
    return isOn ? "[ 켜짐 ]" : "[ 꺼짐 ]";
}

SettingsScene::SettingsScene(GameContext& context)
    : m_context(context)
{
}

SceneResult SettingsScene::update(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_cursor = (m_cursor + kItemCount - 1) % kItemCount;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Down:
            m_cursor = (m_cursor + 1) % kItemCount;
            m_context.sound.play(Sfx::Select);
            break;
        case Command::Left:
        case Command::Right:
        case Command::Confirm:
            if (m_cursor == kItemCount - 1)
            {
                if (command == Command::Confirm)
                {
                    m_context.sound.play(Sfx::Select);
                    return SceneResult::Back;   // 돌아가기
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
    if (m_cursor == 0)
    {
        m_context.sound.setEnabled(!m_context.sound.isEnabled());
    }
    else if (m_cursor == 1)
    {
        m_context.isDemoMode = !m_context.isDemoMode;
    }
    m_context.sound.play(Sfx::Select);   // 효과음을 켰을 때 바로 들려서 확인할 수 있다
}

void SettingsScene::render(Renderer& renderer) const
{
    drawCentered(renderer, 3, "설정", Color::Yellow);

    const std::string labels[kItemCount] = {
        TextUtil::padRight("효과음", 14) + onOff(m_context.sound.isEnabled()),
        TextUtil::padRight("시연 모드", 14) + onOff(m_context.isDemoMode),
        "돌아가기",
    };
    for (int i = 0; i < kItemCount; ++i)
    {
        const bool isSelected = i == m_cursor;
        renderer.drawText(Point{kListX, kListTop + i * 2}, std::string(isSelected ? "> " : "  ") + labels[i],
                          isSelected ? Color::Yellow : Color::Gray);
    }

    // 고른 항목 설명
    if (m_cursor == 0)
    {
        drawCentered(renderer, 16, "박스 고정·출고·파손 등의 효과음을 켜고 끈다. (Windows에서만 소리가 난다)", Color::Gray);
    }
    else if (m_cursor == 1)
    {
        drawCentered(renderer, 16, "발표·테스트용. 모든 근무일이 열리고, 플레이 중 C로 즉시 클리어,", Color::Gray);
        drawCentered(renderer, 17, "F로 즉시 실패할 수 있다. 스토리·엔딩을 빠르게 보여줄 때 쓴다.", Color::Gray);
    }

    drawCentered(renderer, 23, "↑↓ 선택    Enter·←→ 바꾸기    Esc 타이틀로", Color::DarkGray);
}
