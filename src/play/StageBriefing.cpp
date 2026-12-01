#include "StageBriefing.h"

#include "../render/Renderer.h"
#include "../render/TextUtil.h"

static const Point kFrame = {2, 0};
static const int kFrameWidth = 76;
static const int kFrameHeight = 23;
static const int kLabelX = 6;                // "목표", "기본급" 같은 이름
static const int kValueX = 18;               // 그 값
static const int kNameX = 9;                 // 박스·기믹 이름
static const int kTextX = 26;                // 박스·기믹 설명
static const int kTextWidth = 48;            // 설명 한 줄 폭 (창 오른쪽 벽 안쪽까지)

StageBriefing::StageBriefing(const Stage& stage)
    : m_stage(stage)
{
    // 오늘 나올 수 있는 박스를 하나씩 만들어서 스스로 설명하게 한다
    const BoxFactory& factory = stage.boxFactory();
    for (BoxKind kind : factory.kinds())
    {
        const std::unique_ptr<Box> sample = factory.makeBox(kind, ShapeType::T);
        const Cell cell = sample->cell();
        BoxLine line;
        line.glyph = glyphOf(cell.kind);
        line.color = cell.color;
        line.name = sample->kindName();
        line.description = TextUtil::wrap(sample->description(), kTextWidth);
        m_boxes.push_back(line);
    }

    for (const auto& gimmick : stage.gimmicks())
    {
        GimmickLine line;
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

    const std::string title = "[ " + m_stage.title() + " ]  근무 안내";
    renderer.drawText(Point{TextUtil::centerX(title, kFrame.x, kFrameWidth), 1}, title, Color::Yellow);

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
    renderer.drawText(Point{kValueX, y}, TextUtil::formatNumber(m_stage.baseWage()) + "원 (실패하면 절반) + 출고 수당", Color::White);
    y += 2;

    renderer.drawText(Point{kLabelX, y}, "오늘 나오는 박스", Color::White);
    ++y;
    for (const BoxLine& box : m_boxes)
    {
        renderer.drawText(Point{kNameX, y}, box.glyph, box.color);
        renderer.drawText(Point{kNameX + 3, y}, box.name, Color::White);
        for (const std::string& text : box.description)
        {
            renderer.drawText(Point{kTextX, y}, text, Color::Gray);
            ++y;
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
    for (const GimmickLine& gimmick : m_gimmicks)
    {
        renderer.drawText(Point{kNameX, y}, gimmick.name, Color::Yellow);
        for (const std::string& text : gimmick.description)
        {
            renderer.drawText(Point{kTextX, y}, text, Color::Gray);
            ++y;
        }
    }

    renderer.drawText(Point{TextUtil::centerX(footer, kFrame.x, kFrameWidth), kFrame.y + kFrameHeight - 2}, footer, Color::White);
}
