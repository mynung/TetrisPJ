#include "StageBriefing.h"

#include "../render/Renderer.h"
#include "../render/TextUtil.h"

constexpr Point kFrame = {2, 0};
constexpr int kFrameWidth = 76;
constexpr int kFrameHeight = 23;
constexpr int kLabelX = 6;                // "목표", "기본급" 같은 이름
constexpr int kValueX = 18;               // 그 값
constexpr int kNameX = 9;                 // 박스·기믹 이름
constexpr int kTextX = 26;                // 박스·기믹 설명
constexpr int kTextWidth = 48;            // 설명 한 줄 폭 (창 오른쪽 벽 안쪽까지)
constexpr int kLastLineY = kFrame.y + kFrameHeight - 4;   // 내용은 이 줄까지 (그 아래는 빈 줄과 안내 줄)

StageBriefing::StageBriefing(const Stage& stage)
    : m_stage(stage)
{
    // 오늘 나올 수 있는 박스의 견본에게 스스로 설명하게 한다
    const BoxFactory& factory = stage.boxFactory();
    for (int i = 0; i < factory.kindCount(); ++i)
    {
        const Box& sample = factory.kind(i);
        const Cell cell = sample.cell();
        BriefingBoxLine line;
        line.glyph = cell.glyph;
        line.color = cell.color;
        line.name = sample.kindName();
        line.description = TextUtil::wrap(sample.description(), kTextWidth);
        m_boxes.push_back(line);
    }

    for (const auto& gimmick : stage.gimmicks())
    {
        BriefingGimmickLine line;
        line.name = gimmick->name();
        line.description = TextUtil::wrap(gimmick->description(), kTextWidth);
        m_gimmicks.push_back(line);
    }
}

void StageBriefing::draw(Renderer& renderer, const std::string& footer) const
{
    const ClearCondition& condition = m_stage.clearCondition();

    renderer.fillRect(kFrame, kFrameWidth, kFrameHeight);
    renderer.drawFrame(kFrame, kFrameWidth, kFrameHeight, Color::Yellow);
    renderer.drawCentered(kFrame.x, kFrameWidth, 1, "[ " + m_stage.title() + " ]  근무 안내", Color::Yellow);

    int y = 3;
    renderer.drawText(Point{kLabelX, y}, "목표", Color::Gray);
    renderer.drawText(Point{kValueX, y}, condition.describe(), Color::White);
    ++y;
    const std::string bonusRule = condition.bonusRule();
    if (!bonusRule.empty())
    {
        renderer.drawText(Point{kLabelX, y}, "조기 완료", Color::Gray);
        renderer.drawText(Point{kValueX, y}, bonusRule, Color::Green);
        ++y;
    }
    renderer.drawText(Point{kLabelX, y}, "기본급", Color::Gray);
    renderer.drawText(Point{kValueX, y}, TextUtil::won(m_stage.baseWage()) + " (실패하면 절반) + 출고 수당", Color::White);
    y += 2;

    // 박스·기믹 설명이 다 들어갈 자리가 있나: 제목 2줄 + 빈 줄 1 + 설명 줄들
    int needed = 3;
    for (const BriefingBoxLine& box : m_boxes)
    {
        needed += static_cast<int>(box.description.size());
    }
    int gimmickLines = 0;
    for (const BriefingGimmickLine& gimmick : m_gimmicks)
    {
        gimmickLines += static_cast<int>(gimmick.description.size());
    }
    needed += gimmickLines > 0 ? gimmickLines : 1;
    const bool isCompact = y + needed - 1 > kLastLineY;   // 모자라면 설명을 첫 줄만

    renderer.drawText(Point{kLabelX, y}, "오늘 나오는 박스", Color::White);
    ++y;
    for (const BriefingBoxLine& box : m_boxes)
    {
        renderer.drawBlock(Point{kNameX, y}, box.glyph, box.color);
        renderer.drawText(Point{kNameX + 3, y}, box.name, Color::White);
        for (const std::string& text : box.description)
        {
            renderer.drawText(Point{kTextX, y}, text, Color::Gray);
            ++y;
            if (isCompact)
            {
                break;
            }
        }
    }
    ++y;

    renderer.drawText(Point{kLabelX, y}, "오늘의 변수", Color::White);
    ++y;
    if (m_gimmicks.empty())
    {
        const std::string none = m_stage.hasTutorial() ? "없음. 오 선배가 옆에서 조작을 알려 준다" : "없음";
        renderer.drawText(Point{kNameX, y}, none, Color::Gray);
    }
    for (const BriefingGimmickLine& gimmick : m_gimmicks)
    {
        renderer.drawText(Point{kNameX, y}, gimmick.name, Color::Yellow);
        for (const std::string& text : gimmick.description)
        {
            renderer.drawText(Point{kTextX, y}, text, Color::Gray);
            ++y;
            if (isCompact)
            {
                break;
            }
        }
    }

    renderer.drawCentered(kFrame.x, kFrameWidth, kFrame.y + kFrameHeight - 2, footer, Color::White);
}
