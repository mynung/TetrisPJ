#include "HelpScene.h"

#include <algorithm>   // find [14주]

#include "../input/InputHandler.h"
#include "../play/PayKeeper.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"
#include "../stage/ClearCondition.h"

constexpr Point kFrame = {2, 1};
constexpr int kFrameWidth = 76;
constexpr int kFrameHeight = 21;
constexpr int kTextX = 6;
constexpr int kFirstLineY = 4;
constexpr int kBoxNameX = kTextX + 3;    // 박스 쪽: 글자(2열) 다음 이름
constexpr int kBoxTextX = 20;            // 박스 쪽: 규칙 설명 시작
constexpr int kBoxTextWidth = 54;        // 박스 쪽: 설명 한 줄 폭 (창 오른쪽 벽 안쪽까지)

HelpScene::HelpScene(GameContext& context)
    : m_context(context)
{
    buildPages();
}

SceneResult HelpScene::update(InputHandler& input)
{
    const int count = static_cast<int>(m_pages.size());
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Left:
        case Command::Up:
            if (m_page > 0)
            {
                --m_page;
                m_context.sound().play(Sfx::Select);
            }
            break;
        case Command::Right:
        case Command::Down:
        case Command::Confirm:
            if (m_page + 1 < count)
            {
                ++m_page;
                m_context.sound().play(Sfx::Select);
            }
            else if (command == Command::Confirm)
            {
                return SceneResult::Back;   // 마지막 쪽에서 Enter = 다 읽음
            }
            break;
        case Command::Cancel:
            return SceneResult::Back;
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

void HelpScene::render(Renderer& renderer) const
{
    const HelpPage& page = m_pages[static_cast<std::size_t>(m_page)];
    renderer.drawFrame(kFrame, kFrameWidth, kFrameHeight, Color::Gray);
    const std::string title = "게임 설명 · " + page.title + "  (" + std::to_string(m_page + 1) + "/" + std::to_string(m_pages.size()) + ")";
    renderer.drawCentered(kFrame.y + 1, title, Color::Yellow);

    int y = kFirstLineY;
    for (const HelpLine& line : page.lines)
    {
        if (line.glyph.empty())
        {
            renderer.drawText(Point{kTextX, y}, line.text, line.color);
        }
        else
        {
            renderer.drawBlock(Point{kTextX, y}, line.glyph, line.glyphColor);
            renderer.drawText(Point{kBoxNameX, y}, line.text, line.color);
        }
        ++y;
    }
    renderer.drawCentered(23, "←→ 쪽 넘기기    Esc 타이틀로", Color::DarkGray);
}

void HelpScene::buildPages()
{
    m_pages.push_back(controlsPage());
    m_pages.push_back(boxesPage());
    m_pages.push_back(wagePage());
    m_pages.push_back(daysPage());
}

HelpPage HelpScene::controlsPage() const
{
    HelpPage page;
    page.title = "조작";
    page.lines = {
        {"←  →     박스를 좌우로 옮긴다", Color::White},
        {"↑        박스를 돌린다 (중량 박스는 못 돌린다)", Color::White},
        {"↓        한 칸 내린다. 살살 놓을 때 쓴다", Color::White},
        {"Space    바닥까지 한 번에 내린다. 빠르지만 파손 위험", Color::White},
        {"P        일시정지 + 오늘의 근무 안내 보기", Color::White},
        {"Esc      일시정지 메뉴 (계속하기 / 처음부터 / 근무일 선택)", Color::White},
        {"Enter    대사 넘기기, 메뉴 고르기", Color::White},
        {"", Color::Gray},
        {"가로 한 줄을 빈틈없이 채우면 그 단이 출고되어 사라진다.", Color::Gray},
        {"박스가 짐칸 천장 위까지 쌓이면 그날은 적재 실패.", Color::Gray},
        {"한/영 키가 한글 상태면 P와 이름 입력이 안 된다. 영문 상태로 바꾼다.", Color::Gray},
        {"", Color::Gray},
        {"시연 모드(설정): 모든 근무일이 열리고, 시연 판은 랭킹에 안 남는다.", Color::DarkGray},
        {"  C 즉시 클리어 · F 즉시 실패 · 숫자 키 다음 박스·기믹 바로 보기", Color::DarkGray},
    };
    return page;
}

HelpPage HelpScene::boxesPage() const
{
    // 4일 동안 나오는 박스 종류를 처음 나오는 순서대로 모은다. 견본이 스스로 글자·색·이름·규칙을 알려 준다
    HelpPage page;
    page.title = "박스";
    std::vector<std::string> seen;
    for (int day = 1; day <= m_context.dayCount(); ++day)
    {
        const BoxFactory& factory = m_context.stage(day).boxFactory();
        for (int i = 0; i < factory.kindCount(); ++i)
        {
            const Box& box = factory.kind(i);
            if (std::find(seen.begin(), seen.end(), box.kindName()) != seen.end())
            {
                continue;   // 이미 앞 근무일에서 설명한 종류
            }
            seen.push_back(box.kindName());

            const Cell cell = box.cell();
            const std::vector<std::string> rule = TextUtil::wrap(box.description(), kBoxTextWidth);
            const std::string firstLine = rule.empty() ? "" : rule.front();
            page.lines.push_back(HelpLine{TextUtil::padRight(box.kindName(), kBoxTextX - kBoxNameX) + firstLine, Color::White,
                                          cell.glyph, cell.color});
            for (std::size_t line = 1; line < rule.size(); ++line)
            {
                page.lines.push_back(HelpLine{std::string(static_cast<std::size_t>(kBoxTextX - kTextX), ' ') + rule[line], Color::Gray});
            }
            page.lines.push_back(HelpLine{"", Color::Gray});
        }
    }

    const Cell broken = brokenCell();
    page.lines.push_back(HelpLine{TextUtil::padRight("파손", kBoxTextX - kBoxNameX) + "망가진 박스. 보너스 없이 다른 박스처럼 출고된다",
                                  Color::White, broken.glyph, broken.color});
    page.lines.push_back(HelpLine{std::string(static_cast<std::size_t>(kBoxTextX - kTextX), ' ') + "박스가 ▒가 될 때마다 파손 감점 -"
                                      + TextUtil::won(PayKeeper::kBreakPenalty),
                                  Color::Gray});
    page.lines.push_back(HelpLine{"", Color::Gray});
    page.lines.push_back(HelpLine{"근무일마다 다른 숫자(녹는 시간 등)는 그날 근무 안내(P)에 나온다.", Color::DarkGray});
    return page;
}

HelpPage HelpScene::wagePage() const
{
    HelpPage page;
    page.title = "일당과 엔딩";
    page.lines = {
        {"일당 = 기본급 + 출고 수당·보너스 + 조기 완료 - 파손 감점", Color::Yellow},
        {"", Color::Gray},
        {"기본급      근무일마다 다르다. 실패하고 퇴근한 날은 절반", Color::White},
        {"출고 수당   한 번에 1단 " + TextUtil::formatNumber(PayKeeper::kLinePays[1]) + " / 2단 "
             + TextUtil::formatNumber(PayKeeper::kLinePays[2]) + " / 3단 " + TextUtil::formatNumber(PayKeeper::kLinePays[3])
             + " / 4단 " + TextUtil::won(PayKeeper::kLinePays[4]), Color::White},
        {"조기 완료   기준 시간보다 빨리 끝내면 남은 1초당 " + TextUtil::won(ClearCondition::kTimeBonusPerSecond), Color::White},
        {"파손 감점   파손·해동·중량 충격 한 번에 -" + TextUtil::won(PayKeeper::kBreakPenalty), Color::White},
        {"            하루 수당은 0원 밑으로 내려가지 않는다", Color::Gray},
        {"반장 순찰   순찰 중에는 출고 수당과 파손 감점이 모두 2배", Color::White},
        {"", Color::Gray},
        {"엔딩 A   4일 모두 완료 + 수당 합계 " + TextUtil::won(WorkLog::kEndingAPay) + " 이상 + 파손 "
             + std::to_string(WorkLog::kEndingAMaxBreaks) + "회 이하", Color::White},
        {"엔딩 B   4일 모두 완료", Color::White},
        {"엔딩 C   다 끝내지 못하고 퇴근", Color::White},
        {"", Color::Gray},
        {"엔딩을 보고 나면 이름을 남겨 일당 랭킹에 오를 수 있다.", Color::Gray},
    };
    return page;
}

HelpPage HelpScene::daysPage() const
{
    // 근무일 소개: 스테이지 데이터에서 바로 만든다 (스테이지를 고치면 설명도 바뀐다)
    HelpPage page;
    page.title = "근무일";
    for (int day = 1; day <= m_context.dayCount(); ++day)
    {
        const Stage& stage = m_context.stage(day);
        page.lines.push_back(HelpLine{stage.title(), Color::Yellow});
        page.lines.push_back(HelpLine{"    목표 " + stage.clearCondition().describe() + "   ·   기본급 " + TextUtil::won(stage.baseWage()),
                                      Color::White});
        std::string news = "    박스:";
        const BoxFactory& factory = stage.boxFactory();
        for (int i = 0; i < factory.kindCount(); ++i)
        {
            news += " " + factory.kind(i).kindName();
        }
        news += "   변수:";
        for (const auto& gimmick : stage.gimmicks())
        {
            news += " " + gimmick->name();
        }
        if (stage.gimmicks().empty())
        {
            news += stage.hasTutorial() ? " 오 선배의 튜토리얼" : " 없음";
        }
        page.lines.push_back(HelpLine{news, Color::Gray});
        page.lines.push_back(HelpLine{"", Color::Gray});
    }
    return page;
}
