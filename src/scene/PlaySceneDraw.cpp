// PlayScene의 그리기 함수들 (PlayScene.cpp와 같은 클래스)
#include "PlayScene.h"

#include "../render/Renderer.h"
#include "../render/TextUtil.h"

// ---- 화면 배치 ----
constexpr int kWallLeft = 5;                                    // 왼쪽 벽 x
constexpr int kBoardTop = 1;                                    // 게임판 맨 위 줄 y
constexpr Point kCellOrigin = {kWallLeft + 2, kBoardTop};       // 게임판 (0, 0) 칸의 화면 위치
constexpr int kWallRight = kWallLeft + 2 + Board::kWidth * 2;   // 오른쪽 벽 x
constexpr int kFloorY = kBoardTop + Board::kHeight;             // 바닥 줄 y
constexpr int kBoardInnerWidth = Board::kWidth * 2;             // 벽 안쪽 화면 열 수

constexpr int kHudX = 36;
constexpr Point kNextFrame = {kHudX, 1};       // 다음 박스 틀 (6칸 × 6줄)
constexpr Point kNextOrigin = {kHudX + 2, 2};
constexpr int kHudTitleY = 9;
constexpr int kHudFirstRowY = 11;              // HUD 숫자 줄 (11~16줄)
constexpr int kGimmickY = 17;                  // 기믹마다 한 줄 (17~18줄)
constexpr int kNoticeTop = 19;
constexpr int kNoticeBottom = 21;
constexpr Point kDemoKeys = {2, 22};           // 시연 키 안내
constexpr Point kControls = {2, 23};
constexpr Point kDemoControls = {2, 24};
constexpr int kHudLabelWidth = 12;
constexpr int kHudValueWidth = 14;

constexpr int kTimeWarningMs = 30000;   // 남은 시간 30초 이하 → 빨간색
constexpr int kThawWarningMs = 10000;   // 냉동 칸이 녹기 10초 전부터 깜빡인다
constexpr int kThawBlinkMs = 250;

// HUD 한 줄 (이름 왼쪽, 값 오른쪽 정렬)
static std::string hudRow(const std::string& label, const std::string& value)
{
    return TextUtil::padRight(label, kHudLabelWidth) + TextUtil::padLeft(value, kHudValueWidth);
}

// 연출용: 시간에 따라 1~count로 늘어나는 개수
static int progressCount(int elapsedMs, int durationMs, int count)
{
    if (elapsedMs >= durationMs)
    {
        return count;
    }
    return elapsedMs * count / durationMs + 1;
}

void PlayScene::render(Renderer& renderer) const
{
    // 안내 페이지는 화면을 거의 다 덮는다
    if (m_phase == PlayPhase::Briefing)
    {
        m_briefing.draw(renderer, "Enter 근무 시작    Esc 메뉴");
        drawControls(renderer);
        return;
    }
    if (m_phase == PlayPhase::Paused)
    {
        m_briefing.draw(renderer, "일시정지    P·Enter 계속하기    Esc 메뉴");
        drawControls(renderer);
        return;
    }

    drawWalls(renderer);
    switch (m_phase)
    {
    case PlayPhase::Menu:
        drawMenu(renderer);
        break;
    case PlayPhase::ClearingLines:
        drawStack(renderer);
        drawLineClearEffect(renderer);
        break;
    case PlayPhase::Finishing:
        drawFinishEffect(renderer);
        break;
    case PlayPhase::Result:
        drawFinishEffect(renderer);
        drawResult(renderer);
        break;
    case PlayPhase::Playing:
    case PlayPhase::Breaking:
    case PlayPhase::Briefing:
    case PlayPhase::Paused:
        drawStack(renderer);
        drawFalling(renderer);
        break;
    }

    drawNext(renderer);
    drawHud(renderer);
    drawNotices(renderer);
    drawDemoKeys(renderer);
    drawControls(renderer);
}

void PlayScene::drawControls(Renderer& renderer) const
{
    if (m_isImeWarning)
    {
        renderer.drawText(kControls, "한글 입력 상태라 P가 안 먹는다. 한/영 키를 눌러 영문으로 바꿔 주세요.", Color::Yellow);
    }
    else
    {
        renderer.drawText(kControls, "←→ 이동  ↑ 회전  ↓ 내리기  Space 바로 내리기  P 일시정지  Esc 메뉴", Color::Gray);
    }
    if (m_context.isDemoMode())
    {
        renderer.drawText(kDemoControls, "[시연 모드] C 즉시 클리어   F 즉시 실패   숫자 키 다음 박스·기믹", Color::Violet);
    }
}

void PlayScene::drawDemoKeys(Renderer& renderer) const
{
    if (m_context.isDemoMode())
    {
        renderer.drawText(kDemoKeys, m_demoKeys, Color::DarkViolet);
    }
}

void PlayScene::drawWalls(Renderer& renderer) const
{
    const Color color = m_stage.wallColor();   // 날짜마다 다른 벽 색
    for (int y = kBoardTop; y < kFloorY; ++y)
    {
        renderer.drawBlock(Point{kWallLeft, y}, "■", color);
        renderer.drawBlock(Point{kWallRight, y}, "■", color);
    }
    for (int x = kWallLeft; x <= kWallRight; x += 2)
    {
        renderer.drawBlock(Point{x, kFloorY}, "■", color);
    }
}

Color PlayScene::stackColor(const Cell& cell) const
{
    // 곧 녹는 냉동 칸은 깜빡인다
    if (cell.kind == CellKind::Frozen && cell.thawLeftMs > 0 && cell.thawLeftMs <= kThawWarningMs)
    {
        return (m_playTimeMs / kThawBlinkMs) % 2 == 0 ? Color::White : cell.color;
    }
    return cell.color;
}

void PlayScene::drawStack(Renderer& renderer) const
{
    for (int y = 0; y < Board::kHeight; ++y)
    {
        for (int x = 0; x < Board::kWidth; ++x)
        {
            const Cell& cell = m_board.at(Point{x, y});
            if (!cell.isEmpty())
            {
                renderer.drawCell(kCellOrigin, Point{x, y}, cell.glyph, stackColor(cell));
            }
        }
    }
}

void PlayScene::drawFalling(Renderer& renderer) const
{
    if (!m_current)
    {
        return;
    }
    const Cell cell = m_current->cell();
    std::string glyph = cell.glyph;
    Color color = cell.color;
    if (m_phase == PlayPhase::Breaking)
    {
        // 깨지는 중: 깨지기 전 글자가 두 번 깜빡인다
        glyph = m_breakingGlyph;
        color = (m_effectTimeMs / kBreakFlashStepMs) % 2 == 0 ? Color::Red : Color::DarkGray;
    }
    for (const Point& p : m_current->cellsAt(m_position))
    {
        renderer.drawCell(kCellOrigin, p, glyph, color);
    }
}

void PlayScene::drawLineClearEffect(Renderer& renderer) const
{
    // 줄을 □로 칠한 뒤 왼쪽부터 지운다
    const int halfMs = kLineClearMs / 2;
    const bool isErasing = m_effectTimeMs >= halfMs;
    const int count = isErasing ? progressCount(m_effectTimeMs - halfMs, halfMs, Board::kWidth)
                                : progressCount(m_effectTimeMs, halfMs, Board::kWidth);
    for (int row : m_clearingRows)
    {
        for (int x = 0; x < Board::kWidth; ++x)
        {
            if (isErasing)
            {
                renderer.drawCell(kCellOrigin, Point{x, row}, x < count ? "  " : "□", Color::Blue);
            }
            else if (x < count)
            {
                renderer.drawCell(kCellOrigin, Point{x, row}, "□", Color::Blue);
            }
        }
    }
}

void PlayScene::drawFinishEffect(Renderer& renderer) const
{
    const int rows = m_phase == PlayPhase::Result ? Board::kHeight : progressCount(m_effectTimeMs, kFinishMs, Board::kHeight);
    const int firstRow = Board::kHeight - rows;   // 아래에서부터 한 줄씩

    if (m_isCleared)
    {
        // 클리어: 게임판을 아래부터 한 줄씩 □로 채운다
        drawStack(renderer);
        for (int y = firstRow; y < Board::kHeight; ++y)
        {
            for (int x = 0; x < Board::kWidth; ++x)
            {
                renderer.drawCell(kCellOrigin, Point{x, y}, "□", Color::White);
            }
        }
        return;
    }

    // 실패: 쌓인 박스를 아래부터 어두운 회색으로 바꾼다
    for (int y = 0; y < Board::kHeight; ++y)
    {
        for (int x = 0; x < Board::kWidth; ++x)
        {
            const Cell& cell = m_board.at(Point{x, y});
            if (!cell.isEmpty())
            {
                renderer.drawCell(kCellOrigin, Point{x, y}, cell.glyph, y >= firstRow ? Color::DarkGray : cell.color);
            }
        }
    }
    if (m_current)
    {
        for (const Point& p : m_current->cellsAt(m_position))
        {
            renderer.drawCell(kCellOrigin, p, m_current->cell().glyph, Color::DarkGray);
        }
    }
}

void PlayScene::drawMenu(Renderer& renderer) const
{
    renderer.fillRect(kCellOrigin, kBoardInnerWidth, Board::kHeight);
    renderer.drawCentered(kCellOrigin.x, kBoardInnerWidth, 7, "일시정지 메뉴", Color::White);
    for (int i = 0; i < m_menu.count(); ++i)
    {
        const bool isSelected = i == m_menu.index();
        const std::string item = std::string(isSelected ? "> " : "  ") + kMenuItems[static_cast<std::size_t>(i)];
        renderer.drawText(Point{kCellOrigin.x + 6, 9 + i * 2}, item, isSelected ? Color::Yellow : Color::Gray);
    }
    renderer.drawCentered(kCellOrigin.x, kBoardInnerWidth, 16, "↑↓ 선택  Enter 확인  Esc 닫기", Color::DarkGray);
}

void PlayScene::drawResult(Renderer& renderer) const
{
    // 게임판 위에 겹쳐 띄우는 결과 창
    const int height = static_cast<int>(m_resultLines.size()) + 5;
    const Point frame = {kWallLeft, 5};
    const int width = kWallRight - kWallLeft + 2;
    const Color color = m_isCleared ? Color::Yellow : Color::Red;
    renderer.fillRect(frame, width, height);
    renderer.drawFrame(frame, width, height, color);

    renderer.drawCentered(frame.x, width, frame.y + 1, m_resultTitle, color);
    int y = frame.y + 2;
    for (int i = 0; i < static_cast<int>(m_resultLines.size()); ++i)
    {
        const bool isTotal = i + 1 == static_cast<int>(m_resultLines.size());   // 마지막 줄 = 오늘 일당
        renderer.drawText(Point{frame.x + 3, y}, m_resultLines[static_cast<std::size_t>(i)], isTotal ? Color::Yellow : Color::White);
        ++y;
    }
    renderer.drawCentered(frame.x, width, frame.y + height - 2, "Enter 계속", Color::Gray);
}

void PlayScene::drawNext(Renderer& renderer) const
{
    renderer.drawFrame(kNextFrame, 12, 6, Color::Gray);
    if (!m_next)
    {
        return;
    }
    const Cell cell = m_next->cell();
    for (const Point& offset : ShapeTable::cells(m_next->shape(), 0))
    {
        renderer.drawCell(kNextOrigin, offset, cell.glyph, cell.color);
    }
    renderer.drawText(Point{kHudX, 7}, "다음: " + m_next->kindName(), cell.color);
}

void PlayScene::drawHud(Renderer& renderer) const
{
    const StageProgress now = progress();
    const ClearCondition& condition = m_stage.clearCondition();

    renderer.drawText(Point{kHudX, kHudTitleY}, m_stage.title(), Color::White);

    int y = kHudFirstRowY;
    renderer.drawText(Point{kHudX, y++}, hudRow("기본급", TextUtil::won(m_stage.baseWage())), Color::Gray);
    // 수당 = 번 돈 - 감점 (0원 아래로는 안 보인다)
    const int netPay = m_pay.earned() - m_pay.penalty();
    renderer.drawText(Point{kHudX, y++}, hudRow("수당", "+" + TextUtil::won(netPay > 0 ? netPay : 0)), Color::White);

    // 조기 완료 수당: 판 중에는 지금 끝내면 받을 금액, 끝나면 받은 금액
    const bool isOver = m_phase == PlayPhase::Finishing || m_phase == PlayPhase::Result;
    const int bonus = isOver ? m_awardedBonus : condition.clearBonus(now);
    renderer.drawText(Point{kHudX, y++}, hudRow(isOver ? "조기 완료" : "지금 끝내면", "+" + TextUtil::won(bonus)),
                      bonus > 0 ? Color::Green : Color::DarkGray);

    const std::string lines = std::to_string(condition.remainingLines(now)) + " / " + std::to_string(condition.targetLines());
    renderer.drawText(Point{kHudX, y++}, hudRow("남은 단", lines), Color::Gray);

    // 파손 한도가 있는 날은 한도도 같이 보여 준다
    const int limit = condition.breakLimit();
    const std::string breaks = std::to_string(m_pay.breaks()) + (limit > 0 ? " / " + std::to_string(limit) : "") + "회";
    renderer.drawText(Point{kHudX, y++}, hudRow("파손", breaks), m_pay.breaks() > 0 ? Color::Red : Color::Gray);

    if (condition.hasTimeLimit())
    {
        const int leftMs = condition.timeLeftMs(now);
        renderer.drawText(Point{kHudX, y++}, hudRow("남은 시간", TextUtil::formatClock(leftMs)),
                          leftMs <= kTimeWarningMs ? Color::Red : Color::Gray);
    }
    else
    {
        renderer.drawText(Point{kHudX, y++}, hudRow("근무 시간", TextUtil::formatElapsed(m_playTimeMs)), Color::Gray);
    }

    // 기믹마다 한 줄씩
    y = kGimmickY;
    for (const auto& gimmick : m_gimmicks)
    {
        const HudLine line = gimmick->hudLine();
        if (!line.text.empty())
        {
            renderer.drawText(Point{kHudX, y}, line.text, line.color);
        }
        ++y;
    }
}

void PlayScene::drawNotices(Renderer& renderer) const
{
    int y = kNoticeTop;
    const bool isOver = m_phase == PlayPhase::Finishing || m_phase == PlayPhase::Result;
    const std::string tip = m_tutorial.currentTip();
    if (!tip.empty() && !isOver)   // 끝난 판에는 팁을 남기지 않는다
    {
        renderer.drawText(Point{kHudX, y++}, "[오 선배]", Color::Green);
        renderer.drawText(Point{kHudX, y++}, tip, Color::White);
    }
    // 자리가 모자라면 최근 알림부터
    const auto& notices = m_notices.notices();
    const int room = kNoticeBottom - y + 1;
    const int count = static_cast<int>(notices.size());
    for (int i = count > room ? count - room : 0; i < count; ++i)
    {
        const Notice& notice = notices[static_cast<std::size_t>(i)];
        renderer.drawText(Point{kHudX, y++}, notice.text, notice.color);
    }
}
