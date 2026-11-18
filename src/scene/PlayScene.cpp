#include "PlayScene.h"

#include <algorithm>
#include <array>
#include <string_view>

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

namespace
{
    using std::chrono::milliseconds;

    // ---- 화면 배치 (기획안 "플레이 화면", 원본 ab_x = 5, ab_y = 1) ----
    constexpr int kWallLeft = 5;                                     // 왼쪽 벽 x
    constexpr int kBoardTop = 1;                                     // 게임판 맨 위 줄 y
    constexpr Point kCellOrigin{kWallLeft + 2, kBoardTop};           // 게임판 (0, 0) 칸의 화면 위치
    constexpr int kWallRight = kCellOrigin.x + Board::kWidth * 2;    // 오른쪽 벽 x
    constexpr int kFloorY = kBoardTop + Board::kHeight;              // 바닥 줄 y
    constexpr int kBoardInnerWidth = Board::kWidth * 2;              // 벽 안쪽 화면 열 수

    constexpr int kHudX = 36;
    constexpr Point kNextFrame{kHudX, 1};                            // 다음 박스 틀 (6칸 × 6줄)
    constexpr Point kNextOrigin{kHudX + 2, 2};
    constexpr int kNoticeTop = 17;
    constexpr int kNoticeBottom = 20;
    constexpr Point kControls{2, 23};
    constexpr int kHudLabelWidth = 10;
    constexpr int kHudValueWidth = 10;

    // ---- 규칙 ----
    constexpr Point kSpawnPosition{4, -3};   // 가로 5번째 칸, 게임판 위 3칸 밖 (원본 block_start)
    constexpr std::size_t kWallKickCount = 3;        // 회전 보정: 제자리 → 왼쪽 1칸 → 오른쪽 1칸
    constexpr std::array<int, 5> kWallKicks{0, -1, 1, -2, 2};   // 막대만 2칸까지 더 밀어 본다

    // ---- 연출 시간 (기획안 "연출·사운드") ----
    constexpr milliseconds kBreakFlashTime{300};
    constexpr milliseconds kBreakFlashStep{75};
    constexpr milliseconds kLineClearTime{250};
    constexpr milliseconds kFinishTime{500};
    constexpr milliseconds kTimeWarning{30000};   // 남은 시간 30초 이하 → 빨간색
    constexpr long long kTickSeconds = 10;        // 10초 이하 → 매초 경고음

    constexpr std::array<std::string_view, 3> kMenuItems{"계속하기", "처음부터", "근무일 선택"};

    // HUD 한 줄: 이름은 왼쪽 정렬, 값은 오른쪽 정렬해서 숫자 자리를 맞춘다
    std::string hudRow(std::string_view label, std::string_view value)
    {
        return text::padRight(label, kHudLabelWidth) + text::padLeft(value, kHudValueWidth);
    }

    // 날짜마다 벽 색이 바뀐다 (원본: 레벨에 따라 외벽 색이 변함, (level % 6) + 1)
    Color wallColor(int day)
    {
        return static_cast<Color>(((day - 1) % 6) + 1);
    }

    // 0~duration 동안 0~count개로 늘어나는 개수 (연출용)
    int progressCount(milliseconds elapsed, milliseconds duration, int count)
    {
        if (elapsed >= duration)
        {
            return count;
        }
        return static_cast<int>(elapsed.count() * count / duration.count()) + 1;
    }
}

PlayScene::PlayScene(GameContext& context, int day)
    : m_context(context)
    , m_stage(context.stage(day))   // 없는 날짜면 여기서 std::out_of_range
    , m_day(day)
    , m_tutorial(m_stage.hasTutorial(), m_stage.clearCondition().targetLines())
    , m_gimmicks(m_stage.createGimmicks())
    , m_dropInterval(m_stage.dropInterval())
{
    // 판마다 게임판·점수·속도·기믹이 모두 새로 만들어지므로, 재도전해도 이전 판 상태가 남지 않는다
    // (원본은 init()에서 score를 초기화하지 않아 재시작해도 점수가 누적됐다)
    m_next = m_stage.boxFactory().create(m_context.rng);
    spawnNext();
}

void PlayScene::onEnter()
{
    m_timer.reset();
}

// =====================================================================
// 진행
// =====================================================================

SceneResult PlayScene::update(InputHandler& input)
{
    const milliseconds dt = m_timer.tick();

    switch (m_phase)
    {
    case Phase::Playing:
        return updatePlaying(input, dt);
    case Phase::Paused:
        return updatePaused(input);
    case Phase::Menu:
        return updateMenu(input);
    case Phase::Result:
        return updateResult(input);
    case Phase::Breaking:
    case Phase::ClearingLines:
    case Phase::Finishing:
        input.flush();   // 연출 중에는 입력을 받지 않는다
        m_notices.update(dt);
        advanceEffect(dt);
        return SceneResult::Ongoing;
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updatePlaying(InputHandler& input, milliseconds dt)
{
    // 1. 쌓인 키를 모두 처리한다. 도중에 상태가 바뀌면(고정, 일시정지) 남은 키는 다음 프레임으로
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Pause)
        {
            m_phase = Phase::Paused;
            return SceneResult::Ongoing;
        }
        if (command == Command::Cancel)
        {
            m_phase = Phase::Menu;
            m_menuIndex = 0;
            return SceneResult::Ongoing;
        }
        handleCommand(command);
        if (m_phase != Phase::Playing)
        {
            return SceneResult::Ongoing;
        }
    }

    // 2. 게임 시간이 흐른다 (기믹·알림·튜토리얼·제한 시간)
    m_playTime += dt;
    for (const std::unique_ptr<Gimmick>& gimmick : m_gimmicks)
    {
        gimmick->update(dt, *this);
    }
    m_notices.update(dt);
    m_tutorial.update(dt);
    warnTimeLeft();

    // 3. 자동 낙하. 프레임 수가 아니라 실제 시간으로 잰다 (원본: i % speed)
    m_dropTimer += dt;
    if (m_dropTimer >= m_dropInterval)
    {
        m_dropTimer -= m_dropInterval;
        if (m_dropTimer >= m_dropInterval)
        {
            m_dropTimer = milliseconds{0};   // 한 프레임에 여러 칸 떨어지지 않게
        }
        // 더 내려갈 수 없는 상태에서 낙하 타이밍이 오면 고정
        if (!tryShift(Point{0, 1}))
        {
            lockCurrent();
        }
    }

    // 4. 시간 제한 같은 조건은 줄을 지우지 않아도 판정해야 한다
    if (m_phase == Phase::Playing)
    {
        checkConditions();
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updatePaused(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Pause)
        {
            m_phase = Phase::Playing;
            return SceneResult::Ongoing;
        }
        if (command == Command::Cancel)
        {
            m_phase = Phase::Menu;
            m_menuIndex = 0;
            return SceneResult::Ongoing;
        }
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updateMenu(InputHandler& input)
{
    const int count = static_cast<int>(kMenuItems.size());
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_menuIndex = (m_menuIndex + count - 1) % count;
            playSound(Sfx::Select);
            break;
        case Command::Down:
            m_menuIndex = (m_menuIndex + 1) % count;
            playSound(Sfx::Select);
            break;
        case Command::Cancel:
        case Command::Pause:
            m_phase = Phase::Playing;
            return SceneResult::Ongoing;
        case Command::Confirm:
            playSound(Sfx::Select);
            if (m_menuIndex == 1)
            {
                m_context.workLog.countRestart(m_day);   // 처음부터 = 재작업 1회
                return SceneResult::Retry;
            }
            if (m_menuIndex == 2)
            {
                return SceneResult::Back;                // 이 판은 기록하지 않고 근무일 선택으로
            }
            m_phase = Phase::Playing;
            return SceneResult::Ongoing;
        default:
            break;
        }
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updateResult(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Confirm)
        {
            playSound(Sfx::Select);
            return m_isCleared ? SceneResult::Cleared : SceneResult::Failed;
        }
    }
    return SceneResult::Ongoing;
}

void PlayScene::advanceEffect(milliseconds dt)
{
    m_effectTime += dt;
    switch (m_phase)
    {
    case Phase::Breaking:
        if (m_effectTime >= kBreakFlashTime)
        {
            m_phase = Phase::Playing;
            lockCurrent();   // 깜빡임이 끝나면 ▒로 고정
        }
        break;
    case Phase::ClearingLines:
        if (m_effectTime >= kLineClearTime)
        {
            finishLineClear();
        }
        break;
    case Phase::Finishing:
        if (m_effectTime >= kFinishTime)
        {
            m_phase = Phase::Result;
        }
        break;
    default:
        break;
    }
}

void PlayScene::handleCommand(Command command)
{
    switch (command)
    {
    case Command::Left:
        if (tryShift(Point{-1, 0}))
        {
            m_tutorial.onAction(TutorialAction::Move);
        }
        break;
    case Command::Right:
        if (tryShift(Point{1, 0}))
        {
            m_tutorial.onAction(TutorialAction::Move);
        }
        break;
    case Command::Up:
        tryRotate();
        break;
    case Command::Down:
        softDrop();
        break;
    case Command::Drop:
        hardDrop();
        break;
    default:
        break;   // Enter·그 밖의 키는 플레이 중에 쓰지 않는다
    }
}

bool PlayScene::tryShift(Point delta)
{
    if (!m_current)
    {
        return false;
    }
    const Point next = m_position + delta;
    if (!m_board.canPlace(m_current->cellsAt(next)))
    {
        return false;
    }
    m_position = next;
    return true;
}

void PlayScene::tryRotate()
{
    if (!m_current)
    {
        return;
    }
    const int nextRotation = shape::nextRotation(m_current->rotation());
    const std::size_t kicks = m_current->shape() == ShapeType::I ? kWallKicks.size() : kWallKickCount;

    // 원본은 벽 근처에서 회전하면 그냥 회전이 안 됐다. 겹치면 옆으로 밀어서 다시 시도한다
    for (std::size_t i = 0; i < kicks; ++i)
    {
        const Point candidate = m_position + Point{kWallKicks[i], 0};
        if (m_board.canPlace(m_current->cellsAt(candidate, nextRotation)))
        {
            m_current->setRotation(nextRotation);
            m_position = candidate;
            m_tutorial.onAction(TutorialAction::Rotate);
            return;
        }
    }
}

void PlayScene::softDrop()
{
    if (tryShift(Point{0, 1}))
    {
        m_tutorial.onAction(TutorialAction::SoftDrop);
        return;
    }
    lockCurrent();   // 더 내려갈 수 없으면 바로 고정 (원본 KEY_DOWN과 같음)
}

void PlayScene::hardDrop()
{
    if (!m_current)
    {
        return;
    }
    int distance = 0;
    while (tryShift(Point{0, 1}))
    {
        ++distance;
    }
    m_tutorial.onAction(TutorialAction::HardDrop);

    // 박스 종류마다 다른 반응 (다형성): 파손주의만 2칸 이상이면 깨진다
    if (m_current->onHardDrop(distance) == LandingEvent::Broken)
    {
        m_score.applyBreak(scoreMultiplier());
        notify("파손! -" + std::to_string(ScoreKeeper::kBreakPenalty * scoreMultiplier()), Color::Red);
        playSound(Sfx::Break);
        m_phase = Phase::Breaking;
        m_effectTime = milliseconds{0};
        return;
    }
    lockCurrent();
}

void PlayScene::lockCurrent()
{
    if (!m_current)
    {
        return;
    }
    if (!m_board.lock(m_current->cellsAt(m_position), m_current->cell()))
    {
        startFail("적재 실패");   // 짐칸 천장 위까지 쌓임
        return;
    }
    playSound(Sfx::Lock);
    m_current.reset();

    m_clearingRows = m_board.findFullRows();
    if (!m_clearingRows.empty())
    {
        m_phase = Phase::ClearingLines;
        m_effectTime = milliseconds{0};
        playSound(Sfx::Clear);
        return;
    }
    afterLock();
}

void PlayScene::finishLineClear()
{
    const std::vector<Board::Row> removed = m_board.clearRows(m_clearingRows);
    m_clearingRows.clear();
    m_phase = Phase::Playing;

    const LineClearScore result = m_score.scoreLines(removed, scoreMultiplier());
    m_clearedLines += result.lines;

    if (result.lines >= 2)
    {
        notify(std::to_string(result.lines) + "단 동시 출고! +" + text::formatNumber(result.base), Color::White);
    }
    if (result.safeBonus > 0)
    {
        notify("안전 적재 +" + text::formatNumber(result.safeBonus), Color::Green);
    }
    if (result.frozenBonus > 0)
    {
        notify("냉동 묶음 출고 +" + text::formatNumber(result.frozenBonus), Color::Green);
    }
    if (result.safeBonus > 0 || result.frozenBonus > 0)
    {
        playSound(Sfx::Bonus);
    }

    for (const std::unique_ptr<Gimmick>& gimmick : m_gimmicks)
    {
        gimmick->onLinesCleared(result.lines, *this);
    }
    m_tutorial.onAction(TutorialAction::LineClear);
    afterLock();
}

void PlayScene::afterLock()
{
    checkConditions();
    if (m_phase == Phase::Playing)
    {
        spawnNext();
    }
}

void PlayScene::spawnNext()
{
    m_current = std::move(m_next);
    m_next = m_stage.boxFactory().create(m_context.rng);
    m_current->setRotation(0);
    m_position = kSpawnPosition;
    m_dropTimer = milliseconds{0};

    // 나올 자리부터 막혀 있으면 더 쌓을 곳이 없다
    if (!m_board.canPlace(m_current->cellsAt(m_position)))
    {
        startFail("적재 실패");
    }
}

void PlayScene::checkConditions()
{
    const StageProgress now = progress();
    const ClearCondition& condition = m_stage.clearCondition();
    if (condition.isCleared(now))
    {
        startClear();
    }
    else if (condition.isFailed(now))
    {
        startFail(std::string(condition.failReason(now)));
    }
}

void PlayScene::startClear()
{
    const int bonus = m_stage.clearCondition().clearBonus(progress());
    m_score.addBonus(bonus);
    m_context.workLog.record(m_day, DayResult{true, m_clearedLines, m_score.score(), m_score.breaks()});

    m_isCleared = true;
    m_resultTitle = std::to_string(m_day) + "일차 근무 완료!";
    m_resultLines = {"출고 " + std::to_string(m_clearedLines) + "단  점수 " + text::formatNumber(m_score.score())};
    if (bonus > 0)
    {
        m_resultLines.push_back("남은 시간 보너스 +" + text::formatNumber(bonus));
    }
    m_phase = Phase::Finishing;
    m_effectTime = milliseconds{0};
    playSound(Sfx::StageClear);
}

void PlayScene::startFail(std::string reason)
{
    m_context.workLog.record(m_day, DayResult{false, m_clearedLines, m_score.score(), m_score.breaks()});

    m_isCleared = false;
    m_resultTitle = std::move(reason);
    m_resultLines = {"출고 " + std::to_string(m_clearedLines) + "단  점수 " + text::formatNumber(m_score.score())};
    m_phase = Phase::Finishing;
    m_effectTime = milliseconds{0};
    playSound(Sfx::StageFail);
}

void PlayScene::warnTimeLeft()
{
    const auto left = m_stage.clearCondition().timeLeft(progress());
    if (!left)
    {
        return;
    }
    const long long seconds = (left->count() + 999) / 1000;
    if (seconds > 0 && seconds <= kTickSeconds && seconds != m_lastWarnedSecond)
    {
        m_lastWarnedSecond = seconds;
        playSound(Sfx::Tick);
    }
}

StageProgress PlayScene::progress() const
{
    return StageProgress{m_clearedLines, m_playTime};
}

int PlayScene::scoreMultiplier() const
{
    int multiplier = 1;
    for (const std::unique_ptr<Gimmick>& gimmick : m_gimmicks)
    {
        multiplier *= gimmick->scoreMultiplier();
    }
    return multiplier;
}

// =====================================================================
// GimmickHost
// =====================================================================

void PlayScene::notify(const std::string& text, Color color)
{
    m_notices.post(text, color);
}

void PlayScene::playSound(Sfx sfx)
{
    m_context.sound.play(sfx);
}

milliseconds PlayScene::dropInterval() const
{
    return m_dropInterval;
}

void PlayScene::setDropInterval(milliseconds interval)
{
    m_dropInterval = interval;
}

std::mt19937& PlayScene::random()
{
    return m_context.rng;
}

// =====================================================================
// 그리기
// =====================================================================

void PlayScene::render(Renderer& renderer) const
{
    drawWalls(renderer);

    switch (m_phase)
    {
    case Phase::Paused:
        drawPauseScreen(renderer);   // 게임판을 가려 생각할 시간을 벌지 못하게 한다
        break;
    case Phase::Menu:
        drawMenu(renderer);
        break;
    case Phase::ClearingLines:
        drawStack(renderer);
        drawLineClearEffect(renderer);
        break;
    case Phase::Finishing:
    case Phase::Result:
        drawFinishEffect(renderer);
        if (m_phase == Phase::Result)
        {
            drawResult(renderer);
        }
        break;
    case Phase::Playing:
    case Phase::Breaking:
        drawStack(renderer);
        drawFalling(renderer);
        break;
    }

    drawNext(renderer);
    drawHud(renderer);
    drawNotices(renderer);
    renderer.drawText(kControls, "←→ 이동  ↑ 회전  ↓ 내리기  Space 바로 내리기  P 일시정지  Esc 메뉴", Color::Gray);
}

void PlayScene::drawWalls(Renderer& renderer) const
{
    const Color color = wallColor(m_day);
    for (int y = kBoardTop; y < kFloorY; ++y)
    {
        renderer.drawText(Point{kWallLeft, y}, "■", color);
        renderer.drawText(Point{kWallRight, y}, "■", color);
    }
    for (int x = kWallLeft; x <= kWallRight; x += 2)
    {
        renderer.drawText(Point{x, kFloorY}, "■", color);
    }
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
                renderer.drawCell(kCellOrigin, Point{x, y}, glyphOf(cell.kind), cell.color);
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
    Cell cell = m_current->cell();
    std::string_view glyph = glyphOf(cell.kind);
    if (m_phase == Phase::Breaking)
    {
        // 깨지는 중: ▣가 빨강↔회색으로 두 번 깜빡인 뒤 ▒로 고정된다
        glyph = glyphOf(CellKind::Fragile);
        cell.color = (m_effectTime / kBreakFlashStep) % 2 == 0 ? Color::Red : Color::DarkGray;
    }
    // 게임판 위쪽 밖(y < 0)에 있는 칸은 drawCell이 알아서 그리지 않는다
    for (Point p : m_current->cellsAt(m_position))
    {
        renderer.drawCell(kCellOrigin, p, glyph, cell.color);
    }
}

void PlayScene::drawLineClearEffect(Renderer& renderer) const
{
    // 원본처럼 그 줄을 왼쪽부터 □로 칠한 뒤, 다시 왼쪽부터 빈칸으로 지운다 (여러 줄이면 동시에)
    const milliseconds half = kLineClearTime / 2;
    const bool erasing = m_effectTime >= half;
    const int count = erasing ? progressCount(m_effectTime - half, half, Board::kWidth)
                              : progressCount(m_effectTime, half, Board::kWidth);
    for (int row : m_clearingRows)
    {
        for (int x = 0; x < Board::kWidth; ++x)
        {
            if (erasing)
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
    const int rows = m_phase == Phase::Result ? Board::kHeight
                                              : progressCount(m_effectTime, kFinishTime, Board::kHeight);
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
                renderer.drawCell(kCellOrigin, Point{x, y}, glyphOf(cell.kind), y >= firstRow ? Color::DarkGray : cell.color);
            }
        }
    }
    if (m_current)
    {
        for (Point p : m_current->cellsAt(m_position))
        {
            renderer.drawCell(kCellOrigin, p, glyphOf(m_current->cell().kind), Color::DarkGray);
        }
    }
}

void PlayScene::drawPauseScreen(Renderer& renderer) const
{
    renderer.fillRect(kCellOrigin, kBoardInnerWidth, Board::kHeight);
    const auto center = [&](int y, std::string_view s, Color color) {
        renderer.drawText(Point{text::centerX(s, kCellOrigin.x, kBoardInnerWidth), y}, s, color);
    };
    center(9, "일시정지", Color::White);
    center(11, "P  계속하기", Color::Gray);
    center(12, "Esc  메뉴", Color::Gray);
}

void PlayScene::drawMenu(Renderer& renderer) const
{
    renderer.fillRect(kCellOrigin, kBoardInnerWidth, Board::kHeight);
    const auto center = [&](int y, std::string_view s, Color color) {
        renderer.drawText(Point{text::centerX(s, kCellOrigin.x, kBoardInnerWidth), y}, s, color);
    };
    center(7, "일시정지 메뉴", Color::White);
    for (std::size_t i = 0; i < kMenuItems.size(); ++i)
    {
        const bool selected = static_cast<int>(i) == m_menuIndex;
        const std::string item = (selected ? "> " : "  ") + std::string(kMenuItems[i]);
        renderer.drawText(Point{kCellOrigin.x + 6, 9 + static_cast<int>(i) * 2}, item, selected ? Color::Yellow : Color::Gray);
    }
    center(16, "↑↓ 선택  Enter 확인", Color::DarkGray);
}

void PlayScene::drawResult(Renderer& renderer) const
{
    // 게임판 가운데 위에 겹쳐 띄우는 결과 창
    constexpr Point kFrame{kWallLeft, 7};
    constexpr int kWidth = kWallRight - kWallLeft + 2;
    constexpr int kHeight = 7;
    renderer.fillRect(kFrame, kWidth, kHeight);
    renderer.drawFrame(kFrame, kWidth, kHeight, m_isCleared ? Color::Yellow : Color::Red);

    const auto center = [&](int y, std::string_view s, Color color) {
        renderer.drawText(Point{text::centerX(s, kFrame.x, kWidth), y}, s, color);
    };
    center(kFrame.y + 1, m_resultTitle, m_isCleared ? Color::Yellow : Color::Red);
    int y = kFrame.y + 2;
    for (const std::string& line : m_resultLines)
    {
        center(y++, line, Color::White);
    }
    center(kFrame.y + kHeight - 2, "Enter 계속", Color::Gray);
}

void PlayScene::drawNext(Renderer& renderer) const
{
    renderer.drawFrame(kNextFrame, 12, 6, Color::Gray);
    if (!m_next)
    {
        return;
    }
    const Cell cell = m_next->cell();
    for (Point offset : shape::cells(m_next->shape(), 0))
    {
        renderer.drawCell(kNextOrigin, offset, glyphOf(cell.kind), cell.color);
    }
    renderer.drawText(Point{kHudX, 7}, "다음: " + std::string(m_next->kindName()), cell.color);
}

void PlayScene::drawHud(Renderer& renderer) const
{
    const StageProgress now = progress();
    const ClearCondition& condition = m_stage.clearCondition();

    renderer.drawText(Point{kHudX, 9}, m_stage.title(), Color::White);
    renderer.drawText(Point{kHudX, 11}, hudRow("점수", text::formatNumber(m_score.score())), Color::Gray);
    renderer.drawText(Point{kHudX, 12},
                      hudRow("남은 단", std::to_string(condition.remainingLines(now)) + " / " + std::to_string(condition.targetLines())),
                      Color::Gray);

    if (const auto left = condition.timeLeft(now))
    {
        renderer.drawText(Point{kHudX, 13}, hudRow("남은 시간", text::formatClock(*left)),
                          *left <= kTimeWarning ? Color::Red : Color::Gray);
    }

    // 기믹마다 한 줄씩 (컨베이어 속도 → 14줄, 반장 → 15줄)
    int y = 14;
    for (const std::unique_ptr<Gimmick>& gimmick : m_gimmicks)
    {
        if (const auto line = gimmick->hudLine())
        {
            renderer.drawText(Point{kHudX, y}, line->text, line->color);
        }
        ++y;
    }
}

void PlayScene::drawNotices(Renderer& renderer) const
{
    int y = kNoticeTop;
    if (const auto tip = m_tutorial.currentTip())
    {
        renderer.drawText(Point{kHudX, y++}, "[오 선배]", Color::Green);
        renderer.drawText(Point{kHudX, y++}, *tip, Color::White);
    }
    for (const Notice& notice : m_notices.notices())
    {
        if (y > kNoticeBottom)
        {
            break;
        }
        renderer.drawText(Point{kHudX, y++}, notice.text, notice.color);
    }
}
