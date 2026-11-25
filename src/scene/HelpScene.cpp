#include "HelpScene.h"

#include "../input/InputHandler.h"
#include "../play/PayKeeper.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"
#include "../stage/ClearCondition.h"

static const int kScreenWidth = 80;
static const Point kFrame = {2, 1};
static const int kFrameWidth = 76;
static const int kFrameHeight = 21;
static const int kTextX = 6;
static const int kFirstLineY = 4;

static void drawCentered(Renderer& renderer, int y, const std::string& text, Color color)
{
    renderer.drawText(Point{TextUtil::centerX(text, 0, kScreenWidth), y}, text, color);
}

static std::string won(long long amount)
{
    return TextUtil::formatNumber(amount) + "원";
}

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
                m_context.sound.play(Sfx::Select);
            }
            break;
        case Command::Right:
        case Command::Down:
        case Command::Confirm:
            if (m_page + 1 < count)
            {
                ++m_page;
                m_context.sound.play(Sfx::Select);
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
    const HelpPage& page = m_pages[m_page];
    renderer.drawFrame(kFrame, kFrameWidth, kFrameHeight, Color::Gray);
    const std::string title = "게임 설명 · " + page.title + "  (" + std::to_string(m_page + 1) + "/" + std::to_string(m_pages.size()) + ")";
    drawCentered(renderer, kFrame.y + 1, title, Color::Yellow);

    int y = kFirstLineY;
    for (const HelpLine& line : page.lines)
    {
        renderer.drawText(Point{kTextX, y}, line.text, line.color);
        ++y;
    }
    drawCentered(renderer, 23, "←→ 쪽 넘기기    Esc 타이틀로", Color::DarkGray);
}

void HelpScene::buildPages()
{
    HelpPage controls;
    controls.title = "조작";
    controls.lines = {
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
        {"", Color::Gray},
        {"설정에서 시연 모드를 켜면 모든 근무일이 열리고,", Color::DarkGray},
        {"플레이 중 C 즉시 클리어 / F 즉시 실패를 쓸 수 있다. (발표·테스트용)", Color::DarkGray},
    };
    m_pages.push_back(controls);

    const std::string penalty = "(-" + won(PayKeeper::kBreakPenalty) + ")";
    HelpPage boxes;
    boxes.title = "박스";
    boxes.lines = {
        {"■ 일반      빈틈없이 쌓기만 하면 된다", Color::White},
        {"", Color::Gray},
        {"▣ 파손주의  Space로 2칸 이상 떨어뜨리면 깨져서 ▒가 된다 " + penalty, Color::White},
        {"            안 깨고 출고하면 칸당 +" + won(PayKeeper::kSafeLoadPerCell), Color::Gray},
        {"", Color::Gray},
        {"▤ 냉동      쌓고 나서 30~60초 안에 출고 못 하면 녹아서 ▒ " + penalty, Color::White},
        {"            녹기 10초 전부터 깜빡인다", Color::Gray},
        {"            한 줄에 4칸 이상 모아 출고하면 +" + won(PayKeeper::kFrozenBundleBonus), Color::Gray},
        {"", Color::Gray},
        {"▩ 중량      돌릴 수 없다. Space로 세게 떨어뜨리면", Color::White},
        {"            바로 붙어 있는 박스들이 찌그러져 ▒가 된다 " + penalty, Color::Gray},
        {"", Color::Gray},
        {"▒ 파손      망가진 박스. 보너스 없이 다른 박스처럼 출고된다", Color::White},
    };
    m_pages.push_back(boxes);

    HelpPage wage;
    wage.title = "일당과 엔딩";
    wage.lines = {
        {"일당 = 기본급 + 출고 수당 + 조기 완료 수당 - 파손 감점", Color::Yellow},
        {"", Color::Gray},
        {"기본급      근무일마다 다르다. 실패하고 퇴근한 날은 절반", Color::White},
        {"출고 수당   한 번에 1단 " + TextUtil::formatNumber(PayKeeper::kLinePays[1]) + " / 2단 "
             + TextUtil::formatNumber(PayKeeper::kLinePays[2]) + " / 3단 " + TextUtil::formatNumber(PayKeeper::kLinePays[3])
             + " / 4단 " + won(PayKeeper::kLinePays[4]), Color::White},
        {"조기 완료   기준 시간보다 빨리 끝내면 남은 1초당 " + won(ClearCondition::kTimeBonusPerSecond), Color::White},
        {"파손 감점   파손·해동·중량 충격 한 번에 -" + won(PayKeeper::kBreakPenalty), Color::White},
        {"반장 순찰   순찰 중에는 출고 수당과 파손 감점이 모두 2배", Color::White},
        {"", Color::Gray},
        {"엔딩 A   4일 모두 완료 + 수당 합계 " + won(WorkLog::kEndingAPay) + " 이상 + 파손 "
             + std::to_string(WorkLog::kEndingAMaxBreaks) + "회 이하", Color::White},
        {"엔딩 B   4일 모두 완료", Color::White},
        {"엔딩 C   다 끝내지 못하고 퇴근", Color::White},
        {"", Color::Gray},
        {"엔딩을 보고 나면 이름을 남겨 일당 랭킹에 오를 수 있다.", Color::Gray},
    };
    m_pages.push_back(wage);

    // 근무일 소개: 스테이지 데이터에서 바로 만든다 (스테이지를 고치면 설명도 바뀐다)
    HelpPage days;
    days.title = "근무일";
    for (int day = 1; day <= m_context.dayCount(); ++day)
    {
        const Stage& stage = m_context.stage(day);
        days.lines.push_back(HelpLine{stage.title(), Color::Yellow});
        days.lines.push_back(HelpLine{"    목표 " + stage.clearCondition().describe() + "   ·   기본급 " + won(stage.baseWage()), Color::White});
        std::string news = "    박스:";
        for (BoxKind kind : stage.boxFactory().kinds())
        {
            news += " " + stage.boxFactory().makeBox(kind, ShapeType::T)->kindName();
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
        days.lines.push_back(HelpLine{news, Color::Gray});
        days.lines.push_back(HelpLine{"", Color::Gray});
    }
    m_pages.push_back(days);
}
