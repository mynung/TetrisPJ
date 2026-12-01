#include "PlayScene.h"

#include "../input/InputHandler.h"
#include "../render/Renderer.h"
#include "../render/TextUtil.h"

// ---- 화면 배치 (기획안 "플레이 화면", 원본 ab_x = 5, ab_y = 1) ----
const int kWallLeft = 5;                                    // 왼쪽 벽 x
const int kBoardTop = 1;                                    // 게임판 맨 위 줄 y
const Point kCellOrigin = {kWallLeft + 2, kBoardTop};       // 게임판 (0, 0) 칸의 화면 위치
const int kWallRight = kWallLeft + 2 + Board::kWidth * 2;   // 오른쪽 벽 x
const int kFloorY = kBoardTop + Board::kHeight;             // 바닥 줄 y
const int kBoardInnerWidth = Board::kWidth * 2;             // 벽 안쪽 화면 열 수

const int kHudX = 36;
const Point kNextFrame = {kHudX, 1};       // 다음 박스 틀 (6칸 × 6줄)
const Point kNextOrigin = {kHudX + 2, 2};
const int kHudTitleY = 9;
const int kHudFirstRowY = 11;              // 기본급, 수당, 조기 완료, 남은 단, 파손, 시간 (11~16줄)
const int kGimmickY = 17;                  // 기믹마다 한 줄 (17~18줄)
const int kNoticeTop = 19;
const int kNoticeBottom = 21;
const Point kControls = {2, 23};
const Point kDemoControls = {2, 24};
const int kHudLabelWidth = 12;
const int kHudValueWidth = 14;
const int kResultLabelWidth = 11;
const int kResultValueWidth = 11;

// ---- 규칙 ----
const Point kSpawnPosition = {4, -3};          // 가로 5번째 칸, 게임판 위 3칸 밖 (원본 block_start)
const int kWallKicks[] = {0, -1, 1, -2, 2};    // 회전 보정: 제자리 → 왼쪽 1칸 → 오른쪽 1칸 (막대만 2칸까지)
const int kNormalKickCount = 3;
const int kStickKickCount = 5;

// ---- 연출 시간 (기획안 "연출·사운드", ms) ----
const int kBreakFlashMs = 300;
const int kBreakFlashStepMs = 75;
const int kLineClearMs = 250;
const int kFinishMs = 500;
const int kTimeWarningMs = 30000;   // 남은 시간 30초 이하 → 빨간색
const int kTickSeconds = 10;        // 10초 이하 → 매초 경고음
const int kThawWarningMs = 10000;   // 냉동 칸이 녹기 10초 전부터 깜빡인다
const int kThawBlinkMs = 250;

const char* const kMenuItems[] = {"계속하기", "처음부터", "근무일 선택"};
const int kMenuCount = 3;

// HUD 한 줄: 이름은 왼쪽 정렬, 값은 오른쪽 정렬해서 숫자 자리를 맞춘다
static std::string hudRow(const std::string& label, const std::string& value)
{
    return TextUtil::padRight(label, kHudLabelWidth) + TextUtil::padLeft(value, kHudValueWidth);
}

static std::string resultRow(const std::string& label, const std::string& value)
{
    return TextUtil::padRight(label, kResultLabelWidth) + TextUtil::padLeft(value, kResultValueWidth);
}

static std::string won(long long amount)
{
    return TextUtil::formatNumber(amount) + "원";
}

// 날짜마다 벽 색이 바뀐다 (원본: 레벨에 따라 외벽 색이 변함, (level % 6) + 1)
static Color wallColor(int day)
{
    return static_cast<Color>((day - 1) % 6 + 1);
}

// 연출용: 0~durationMs 동안 1~count개로 늘어나는 개수
static int progressCount(int elapsedMs, int durationMs, int count)
{
    if (elapsedMs >= durationMs)
    {
        return count;
    }
    return elapsedMs * count / durationMs + 1;
}

PlayScene::PlayScene(GameContext& context, int day)
    : m_context(context)
    , m_stage(context.stage(day))   // 없는 날짜면 여기서 std::out_of_range
    , m_day(day)
    , m_tutorial(m_stage.hasTutorial(), m_stage.clearCondition().targetLines())
    , m_briefing(m_stage)
    , m_gimmicks(m_stage.createGimmicks())
    , m_dropIntervalMs(m_stage.dropIntervalMs())
{
    // 판마다 게임판·수당·속도·기믹이 모두 새로 만들어지므로, 재도전해도 이전 판 상태가 남지 않는다
    // (원본은 init()에서 score를 초기화하지 않아 재시작해도 점수가 누적됐다)
    m_next = m_stage.boxFactory().create();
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
    const int dtMs = m_timer.tick();

    switch (m_phase)
    {
    case Phase::Briefing:
        return updateBriefing(input);
    case Phase::Playing:
        return updatePlaying(input, dtMs);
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
        m_notices.update(dtMs);
        advanceEffect(dtMs);
        break;
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updateBriefing(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Confirm || command == Command::Drop)
        {
            playSound(Sfx::Select);
            m_phase = Phase::Playing;
            return SceneResult::Ongoing;
        }
        if (command == Command::Cancel)
        {
            openMenu();
            return SceneResult::Ongoing;
        }
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updatePlaying(InputHandler& input, int dtMs)
{
    // 1. 쌓인 키를 모두 처리한다. 도중에 상태가 바뀌면(고정, 일시정지) 남은 키는 다음 프레임으로
    Command command = input.poll();
    while (command != Command::None)
    {
        if (command == Command::Pause)
        {
            m_phase = Phase::Paused;
            return SceneResult::Ongoing;
        }
        if (command == Command::Cancel)
        {
            openMenu();
            return SceneResult::Ongoing;
        }
        handleCommand(command);
        if (m_phase != Phase::Playing)
        {
            return SceneResult::Ongoing;
        }
        command = input.poll();
    }

    // 2. 게임 시간이 흐른다 (기믹·알림·튜토리얼·해동·제한 시간)
    m_playTimeMs += dtMs;
    for (auto& gimmick : m_gimmicks)
    {
        gimmick->update(dtMs, *this);   // *this를 GimmickHost로 넘긴다
    }
    m_notices.update(dtMs);
    m_tutorial.update(dtMs);
    if (m_board.updateThaw(dtMs) > 0)
    {
        applyDamage("냉동 박스 해동!");   // 같은 박스의 칸은 같은 프레임에 녹으므로 한 번으로 센다
    }
    warnTimeLeft();

    // 3. 시간 제한은 줄을 지우지 않아도 판정해야 한다.
    //    자동 낙하보다 먼저 본다: 시간이 다 된 뒤에 고정된 박스로 목표를 채우는 일이 없게
    checkConditions();
    if (m_phase != Phase::Playing)
    {
        return SceneResult::Ongoing;
    }

    // 4. 자동 낙하. 프레임 수가 아니라 실제 시간으로 잰다 (원본: i % speed)
    m_dropTimerMs += dtMs;
    if (m_dropTimerMs >= m_dropIntervalMs)
    {
        m_dropTimerMs = 0;
        // 더 내려갈 수 없는 상태에서 낙하 타이밍이 오면 고정
        if (!tryShift(Point{0, 1}))
        {
            lockCurrent(LandingEvent::None);
        }
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updatePaused(InputHandler& input)
{
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Pause || command == Command::Confirm)
        {
            m_phase = Phase::Playing;
            break;
        }
        if (command == Command::Cancel)
        {
            openMenu();
            break;
        }
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updateMenu(InputHandler& input)
{
    Command command = input.poll();
    while (command != Command::None)
    {
        switch (command)
        {
        case Command::Up:
            m_menuIndex = (m_menuIndex + kMenuCount - 1) % kMenuCount;
            playSound(Sfx::Select);
            break;
        case Command::Down:
            m_menuIndex = (m_menuIndex + 1) % kMenuCount;
            playSound(Sfx::Select);
            break;
        case Command::Cancel:
        case Command::Pause:
            m_phase = m_menuReturnPhase;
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
            m_phase = m_menuReturnPhase;
            return SceneResult::Ongoing;
        default:
            break;
        }
        command = input.poll();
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

void PlayScene::openMenu()
{
    // 설명 페이지에서 메뉴를 열었다가 "계속하기"를 고르면 설명 페이지로 돌아간다 (아직 시작 전)
    m_menuReturnPhase = m_phase == Phase::Briefing ? Phase::Briefing : Phase::Playing;
    m_phase = Phase::Menu;
    m_menuIndex = 0;
}

void PlayScene::advanceEffect(int dtMs)
{
    m_effectTimeMs += dtMs;
    if (m_phase == Phase::Breaking && m_effectTimeMs >= kBreakFlashMs)
    {
        m_phase = Phase::Playing;
        lockCurrent(LandingEvent::None);   // 깜빡임이 끝나면 ▒로 고정
    }
    else if (m_phase == Phase::ClearingLines && m_effectTimeMs >= kLineClearMs)
    {
        finishLineClear();
    }
    else if (m_phase == Phase::Finishing && m_effectTimeMs >= kFinishMs)
    {
        m_phase = Phase::Result;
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
    case Command::DemoClear:
        // 시연·테스트용: 남은 목표를 채운 것으로 치고 바로 클리어 (설정에서 시연 모드를 켰을 때만)
        if (m_context.isDemoMode)
        {
            m_clearedLines = m_stage.clearCondition().targetLines();
            startClear();
        }
        break;
    case Command::DemoFail:
        if (m_context.isDemoMode)
        {
            startFail("적재 실패");
        }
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
    // 중량 박스처럼 돌릴 수 없는 박스는 그대로 둔다 (어떤 박스인지는 묻지 않고 박스에게 물어본다)
    if (!m_current || !m_current->canRotate())
    {
        return;
    }
    const int nextRotation = ShapeTable::nextRotation(m_current->rotation());
    const int kickCount = m_current->shape() == ShapeType::I ? kStickKickCount : kNormalKickCount;

    // 원본은 벽 근처에서 회전하면 그냥 회전이 안 됐다. 겹치면 옆으로 밀어서 다시 시도한다
    for (int i = 0; i < kickCount; ++i)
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
    lockCurrent(LandingEvent::None);   // 더 내려갈 수 없으면 바로 고정 (원본 KEY_DOWN과 같음)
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

    // 박스 종류마다 다른 반응 (다형성): 파손주의는 깨지고, 중량은 주변을 누른다
    const LandingEvent event = m_current->onHardDrop(distance);
    if (event == LandingEvent::Broken)
    {
        applyDamage("파손!");
        m_phase = Phase::Breaking;
        m_effectTimeMs = 0;
        return;
    }
    lockCurrent(event);
}

void PlayScene::lockCurrent(LandingEvent event)
{
    if (!m_current)
    {
        return;
    }
    const std::vector<Point> cells = m_current->cellsAt(m_position);
    if (!m_board.lock(cells, m_current->cell()))
    {
        startFail("적재 실패");   // 짐칸 천장 위까지 쌓임
        return;
    }
    playSound(Sfx::Lock);
    m_current.reset();

    if (event == LandingEvent::Crush)
    {
        // 중량 박스가 세게 떨어짐: 바로 붙은 박스들이 찌그러진다 (어느 칸인지는 게임판이 안다)
        const int crushed = m_board.crushAround(cells);
        if (crushed > 0)
        {
            applyDamage("중량 충격! " + std::to_string(crushed) + "칸 파손");
        }
    }

    m_clearingRows = m_board.findFullRows();
    if (!m_clearingRows.empty())
    {
        m_phase = Phase::ClearingLines;
        m_effectTimeMs = 0;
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

    const LineClearPay result = m_pay.payLines(removed, payMultiplier());
    m_clearedLines += result.lines;

    if (result.lines >= 2)
    {
        notify(std::to_string(result.lines) + "단 동시 출고! +" + won(result.base), Color::White);
    }
    if (result.safeBonus > 0)
    {
        notify("안전 적재 +" + won(result.safeBonus), Color::Green);
    }
    if (result.frozenBonus > 0)
    {
        notify("냉동 묶음 출고 +" + won(result.frozenBonus), Color::Green);
    }
    if (result.safeBonus > 0 || result.frozenBonus > 0)
    {
        playSound(Sfx::Bonus);
    }

    for (auto& gimmick : m_gimmicks)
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
    m_next = m_stage.boxFactory().create();
    m_current->setRotation(0);
    m_position = kSpawnPosition;
    m_dropTimerMs = 0;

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
        startFail(condition.failReason(now));
    }
}

void PlayScene::startClear()
{
    // 빨리 끝낼수록 조기 완료 수당이 크다 (같은 단 수를 채워도 일당이 달라진다)
    const int bonus = m_stage.clearCondition().clearBonus(progress());
    m_pay.addBonus(bonus);
    m_awardedBonus = bonus;
    m_context.workLog.record(m_day, DayResult{true, m_clearedLines, m_pay.pay(), m_pay.breaks()});

    m_isCleared = true;
    m_resultTitle = std::to_string(m_day) + "일차 근무 완료!";
    m_resultLines = resultRows(bonus);
    m_phase = Phase::Finishing;
    m_effectTimeMs = 0;
    playSound(Sfx::StageClear);
}

void PlayScene::startFail(const std::string& reason)
{
    m_context.workLog.record(m_day, DayResult{false, m_clearedLines, m_pay.pay(), m_pay.breaks()});

    m_isCleared = false;
    m_resultTitle = reason;
    m_resultLines = resultRows(0);
    m_phase = Phase::Finishing;
    m_effectTimeMs = 0;
    playSound(Sfx::StageFail);
}

void PlayScene::applyDamage(const std::string& what)
{
    const int penalty = m_pay.applyBreak(payMultiplier());
    notify(what + " -" + won(penalty), Color::Red);
    playSound(Sfx::Break);
}

std::vector<std::string> PlayScene::resultRows(int bonus) const
{
    const int baseWage = m_isCleared ? m_stage.baseWage() : m_stage.baseWage() / 2;
    std::vector<std::string> rows;
    rows.push_back(resultRow("출고", std::to_string(m_clearedLines) + "단"));
    rows.push_back(resultRow("걸린 시간", TextUtil::formatElapsed(m_playTimeMs)));
    rows.push_back(resultRow("파손", std::to_string(m_pay.breaks()) + "회"));
    rows.push_back(resultRow(m_isCleared ? "기본급" : "기본급 절반", won(baseWage)));
    rows.push_back(resultRow("출고 수당", "+" + won(m_pay.pay() - bonus)));
    if (bonus > 0)
    {
        rows.push_back(resultRow("조기 완료", "+" + won(bonus)));
    }
    rows.push_back(resultRow("오늘 일당", won(baseWage + m_pay.pay())));
    return rows;
}

void PlayScene::warnTimeLeft()
{
    const ClearCondition& condition = m_stage.clearCondition();
    if (!condition.hasTimeLimit())
    {
        return;
    }
    const int seconds = (condition.timeLeftMs(progress()) + 999) / 1000;
    if (seconds > 0 && seconds <= kTickSeconds && seconds != m_lastWarnedSecond)
    {
        m_lastWarnedSecond = seconds;
        playSound(Sfx::Tick);
    }
}

StageProgress PlayScene::progress() const
{
    StageProgress now;
    now.clearedLines = m_clearedLines;
    now.elapsedMs = m_playTimeMs;
    return now;
}

int PlayScene::payMultiplier() const
{
    int multiplier = 1;
    for (const auto& gimmick : m_gimmicks)
    {
        multiplier *= gimmick->payMultiplier();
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

int PlayScene::dropIntervalMs() const
{
    return m_dropIntervalMs;
}

void PlayScene::setDropIntervalMs(int intervalMs)
{
    m_dropIntervalMs = intervalMs;
}

// =====================================================================
// 그리기
// =====================================================================

void PlayScene::render(Renderer& renderer) const
{
    // 설명 페이지(시작 전·일시정지)는 화면을 거의 다 덮는다. 일시정지 중 게임판을 보며 생각할 수 없게 하는 효과도 있다
    if (m_phase == Phase::Briefing)
    {
        m_briefing.draw(renderer, "Enter 근무 시작    Esc 메뉴");
        drawControls(renderer);
        return;
    }
    if (m_phase == Phase::Paused)
    {
        m_briefing.draw(renderer, "일시정지    P 계속하기    Esc 메뉴");
        drawControls(renderer);
        return;
    }

    drawWalls(renderer);
    switch (m_phase)
    {
    case Phase::Menu:
        drawMenu(renderer);
        break;
    case Phase::ClearingLines:
        drawStack(renderer);
        drawLineClearEffect(renderer);
        break;
    case Phase::Finishing:
        drawFinishEffect(renderer);
        break;
    case Phase::Result:
        drawFinishEffect(renderer);
        drawResult(renderer);
        break;
    case Phase::Playing:
    case Phase::Breaking:
    case Phase::Briefing:
    case Phase::Paused:
        drawStack(renderer);
        drawFalling(renderer);
        break;
    }

    drawNext(renderer);
    drawHud(renderer);
    drawNotices(renderer);
    drawControls(renderer);
}

void PlayScene::drawControls(Renderer& renderer) const
{
    renderer.drawText(kControls, "←→ 이동  ↑ 회전  ↓ 내리기  Space 바로 내리기  P 일시정지  Esc 메뉴", Color::Gray);
    if (m_context.isDemoMode)
    {
        renderer.drawText(kDemoControls, "[시연 모드] C 즉시 클리어   F 즉시 실패", Color::Violet);
    }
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

Color PlayScene::stackColor(const Cell& cell) const
{
    // 곧 녹는 냉동 칸: 하늘색 ↔ 흰색으로 깜빡여서 "빨리 출고해!"를 알린다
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
                renderer.drawCell(kCellOrigin, Point{x, y}, glyphOf(cell.kind), stackColor(cell));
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
    std::string glyph = glyphOf(cell.kind);
    Color color = cell.color;
    if (m_phase == Phase::Breaking)
    {
        // 깨지는 중: ▣가 빨강↔회색으로 두 번 깜빡인 뒤 ▒로 고정된다
        glyph = glyphOf(CellKind::Fragile);
        color = (m_effectTimeMs / kBreakFlashStepMs) % 2 == 0 ? Color::Red : Color::DarkGray;
    }
    // 게임판 위쪽 밖(y < 0)에 있는 칸은 drawCell이 알아서 그리지 않는다
    for (const Point& p : m_current->cellsAt(m_position))
    {
        renderer.drawCell(kCellOrigin, p, glyph, color);
    }
}

void PlayScene::drawLineClearEffect(Renderer& renderer) const
{
    // 원본처럼 그 줄을 왼쪽부터 □로 칠한 뒤, 다시 왼쪽부터 빈칸으로 지운다 (여러 줄이면 동시에)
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
    const int rows = m_phase == Phase::Result ? Board::kHeight : progressCount(m_effectTimeMs, kFinishMs, Board::kHeight);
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
        for (const Point& p : m_current->cellsAt(m_position))
        {
            renderer.drawCell(kCellOrigin, p, glyphOf(m_current->cell().kind), Color::DarkGray);
        }
    }
}

void PlayScene::drawBoardCentered(Renderer& renderer, int y, const std::string& text, Color color) const
{
    renderer.drawText(Point{TextUtil::centerX(text, kCellOrigin.x, kBoardInnerWidth), y}, text, color);
}

void PlayScene::drawMenu(Renderer& renderer) const
{
    renderer.fillRect(kCellOrigin, kBoardInnerWidth, Board::kHeight);
    drawBoardCentered(renderer, 7, "일시정지 메뉴", Color::White);
    for (int i = 0; i < kMenuCount; ++i)
    {
        const bool isSelected = i == m_menuIndex;
        const std::string item = std::string(isSelected ? "> " : "  ") + kMenuItems[i];
        renderer.drawText(Point{kCellOrigin.x + 6, 9 + i * 2}, item, isSelected ? Color::Yellow : Color::Gray);
    }
    drawBoardCentered(renderer, 16, "↑↓ 선택  Enter 확인", Color::DarkGray);
}

void PlayScene::drawResult(Renderer& renderer) const
{
    // 게임판 가운데 위에 겹쳐 띄우는 결과 창 (벽까지 덮는 폭)
    const int height = static_cast<int>(m_resultLines.size()) + 5;
    const Point frame = {kWallLeft, 5};
    const int width = kWallRight - kWallLeft + 2;
    const Color color = m_isCleared ? Color::Yellow : Color::Red;
    renderer.fillRect(frame, width, height);
    renderer.drawFrame(frame, width, height, color);

    renderer.drawText(Point{TextUtil::centerX(m_resultTitle, frame.x, width), frame.y + 1}, m_resultTitle, color);
    int y = frame.y + 2;
    for (int i = 0; i < static_cast<int>(m_resultLines.size()); ++i)
    {
        const bool isTotal = i + 1 == static_cast<int>(m_resultLines.size());   // 마지막 줄 = 오늘 일당
        renderer.drawText(Point{frame.x + 3, y}, m_resultLines[i], isTotal ? Color::Yellow : Color::White);
        ++y;
    }
    const std::string hint = "Enter 계속";
    renderer.drawText(Point{TextUtil::centerX(hint, frame.x, width), frame.y + height - 2}, hint, Color::Gray);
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
        renderer.drawCell(kNextOrigin, offset, glyphOf(cell.kind), cell.color);
    }
    renderer.drawText(Point{kHudX, 7}, "다음: " + m_next->kindName(), cell.color);
}

void PlayScene::drawHud(Renderer& renderer) const
{
    const StageProgress now = progress();
    const ClearCondition& condition = m_stage.clearCondition();

    renderer.drawText(Point{kHudX, kHudTitleY}, m_stage.title(), Color::White);

    int y = kHudFirstRowY;
    renderer.drawText(Point{kHudX, y++}, hudRow("기본급", won(m_stage.baseWage())), Color::Gray);
    renderer.drawText(Point{kHudX, y++}, hudRow("출고 수당", "+" + won(m_pay.pay() - m_awardedBonus)), Color::White);

    // 지금 끝내면 받을 조기 완료 수당. 시간이 갈수록 줄어든다 → 빨리 끝낸 사람이 더 번다
    // 판이 끝났으면 실제로 받은 금액 (실패면 0원)
    const bool isOver = m_phase == Phase::Finishing || m_phase == Phase::Result;
    const int bonus = isOver ? m_awardedBonus : condition.clearBonus(now);
    renderer.drawText(Point{kHudX, y++}, hudRow("조기 완료", "+" + won(bonus)), bonus > 0 ? Color::Green : Color::DarkGray);

    const std::string lines = std::to_string(condition.remainingLines(now)) + " / " + std::to_string(condition.targetLines());
    renderer.drawText(Point{kHudX, y++}, hudRow("남은 단", lines), Color::Gray);
    renderer.drawText(Point{kHudX, y++}, hudRow("파손", std::to_string(m_pay.breaks()) + "회"),
                      m_pay.breaks() > 0 ? Color::Red : Color::Gray);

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

    // 기믹마다 한 줄씩 (컨베이어 속도 → 17줄, 반장 → 18줄)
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
    const std::string tip = m_tutorial.currentTip();
    if (!tip.empty())
    {
        renderer.drawText(Point{kHudX, y++}, "[오 선배]", Color::Green);
        renderer.drawText(Point{kHudX, y++}, tip, Color::White);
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
