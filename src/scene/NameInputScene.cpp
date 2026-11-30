#include "NameInputScene.h"

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

constexpr int kBlinkHalfMs = 400;

static bool isNameChar(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
}

NameInputScene::NameInputScene(GameContext& context)
    : m_context(context)
{
}

void NameInputScene::onEnter()
{
    m_timer.reset();
}

SceneResult NameInputScene::update(InputHandler& input)
{
    m_blinkMs += m_timer.tick();

    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (input.lastKeyWasNonAscii())
        {
            m_message = "한글 입력 상태다. 한/영 키를 눌러 영문으로 바꿔 주세요";
            continue;
        }
        // 글자 키는 Command와 상관없이 글자로 받는다 (P를 눌러도 일시정지가 아니라 'P')
        const char c = input.lastChar();
        if (isNameChar(c))
        {
            if (static_cast<int>(m_name.length()) < Ranking::kMaxNameLength)
            {
                m_name += c;
                m_message.clear();
            }
            else
            {
                m_message = "이름은 " + std::to_string(Ranking::kMaxNameLength) + "글자까지다";
            }
            continue;
        }

        switch (command)
        {
        case Command::Backspace:
            if (!m_name.empty())
            {
                m_name.pop_back();
            }
            m_message.clear();
            break;
        case Command::Confirm:
            if (!Ranking::isValidName(m_name))
            {
                m_message = "이름을 한 글자 이상 입력하세요";
                break;
            }
            m_context.sound().play(Sfx::Select);
            m_context.setLastRank(m_context.ranking().add(RankEntry{m_name, m_context.totalWage(), m_context.workLog().ending()}));
            return SceneResult::Finished;
        case Command::Cancel:
            return SceneResult::Back;   // 등록하지 않음
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void NameInputScene::render(Renderer& renderer) const
{
    renderer.drawCentered(4, "수고하셨습니다!", Color::Yellow);
    renderer.drawCentered(6, "받은 일당 합계  " + TextUtil::won(m_context.totalWage()), Color::White);
    renderer.drawCentered(9, "랭킹에 남길 이름을 입력하세요 (영문·숫자 " + std::to_string(Ranking::kMaxNameLength) + "글자)", Color::Gray);

    // 입력 칸: [MINHONG_ ]  커서(_)가 깜빡인다
    std::string field = m_name;
    if (static_cast<int>(field.length()) < Ranking::kMaxNameLength)
    {
        field += (m_blinkMs / kBlinkHalfMs) % 2 == 0 ? "_" : " ";
    }
    field = TextUtil::padRight(field, Ranking::kMaxNameLength);
    renderer.drawFrame(Point{28, 11}, 24, 3, Color::Gray);
    renderer.drawCentered(12, field, Color::White);

    if (!m_message.empty())
    {
        renderer.drawCentered(15, m_message, Color::Red);
    }
    renderer.drawCentered(17, "글자가 안 들어가면 한/영 키를 영문 상태로", Color::DarkGray);
    renderer.drawCentered(23, "Enter 등록    Backspace 지우기    Esc 건너뛰기", Color::DarkGray);
}
