#include "PlayScene.h"

#include "../input/InputHandler.h"
#include "../render/TextUtil.h"

// ---- 규칙 ----
constexpr Point kSpawnPosition = {4, -3};   // 가로 5번째 칸, 게임판 위 3칸 밖 (원본 block_start)

// 회전 보정: 돌린 자리가 막히면 옆으로 밀어서 다시 해 본다. 제자리 → 왼쪽 1칸 → 오른쪽 1칸 (막대는 2칸, 3칸까지)
// 맨 오른쪽 열에 세운 막대를 눕히려면 왼쪽으로 3칸까지 밀어야 해서 막대만 3칸까지 본다
constexpr std::array<int, 6> kWallKicks = {0, -1, 1, -2, 2, -3};   // [12주]
constexpr int kNormalKickCount = 3;
constexpr int kStickKickCount = static_cast<int>(kWallKicks.size());

constexpr int kBriefingInputDelayMs = 500;   // 근무 안내가 뜬 뒤 이 시간 동안은 키를 버린다 (대사를 넘기던 연타 막기)
constexpr int kTickSeconds = 10;             // 남은 시간이 이만큼 이하면 매초 경고음
constexpr int kResultLabelWidth = 11;
constexpr int kResultValueWidth = 11;

// 결과 창 한 줄: 이름은 왼쪽, 값은 오른쪽 정렬
static std::string resultRow(const std::string& label, const std::string& value)
{
    return TextUtil::padRight(label, kResultLabelWidth) + TextUtil::padLeft(value, kResultValueWidth);
}

PlayScene::PlayScene(GameContext& context, int day)
    : m_context(context)
    , m_stage(context.stage(day))   // 없는 날짜면 여기서 std::out_of_range
    , m_day(day)
    , m_tutorial(m_stage.hasTutorial(), m_stage.clearCondition().targetLines())
    , m_briefing(m_stage)
    , m_gimmicks(m_stage.createGimmicks())
    , m_dropIntervalMs(m_stage.dropIntervalMs())
    , m_menu(static_cast<int>(kMenuItems.size()))
{
    // 판마다 게임판·수당·속도·기믹이 모두 새로 만들어지므로, 재도전해도 이전 판 상태가 남지 않는다
    // (원본은 init()에서 score를 초기화하지 않아 재시작해도 점수가 누적됐다)
    m_next = m_stage.boxFactory().create();
    spawnNext();
    m_demoKeys = demoKeyGuide();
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
    case PlayPhase::Briefing:
        return updateBriefing(input, dtMs);
    case PlayPhase::Playing:
        return updatePlaying(input, dtMs);
    case PlayPhase::Paused:
        return updatePaused(input);
    case PlayPhase::Menu:
        return updateMenu(input);
    case PlayPhase::Result:
        return updateResult(input);
    case PlayPhase::Breaking:
    case PlayPhase::ClearingLines:
    case PlayPhase::Finishing:
        input.flush();   // 연출 중에는 입력을 받지 않는다
        m_notices.update(dtMs);
        advanceEffect(dtMs);
        break;
    }
    return SceneResult::Ongoing;
}

SceneResult PlayScene::updateBriefing(InputHandler& input, int dtMs)
{
    // 대사를 넘기며 연타한 Space·Enter가 근무 안내를 그냥 지나가거나 박스를 떨어뜨리지 않게 처음 잠깐은 키를 버린다
    m_briefingMs += dtMs;
    if (m_briefingMs < kBriefingInputDelayMs)
    {
        input.flush();
        return SceneResult::Ongoing;
    }
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        if (command == Command::Confirm)   // 시작은 Enter로만 (Space는 플레이 중 하드드롭이라 섞지 않는다)
        {
            playSound(Sfx::Select);
            m_phase = PlayPhase::Playing;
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
    // 1. 쌓인 키를 차례로 처리한다. 도중에 상태가 바뀌면(고정 연출·일시정지·메뉴) 여기서 멈추고,
    //    남은 키는 바뀐 상태가 받는다 (연출 중이면 버려진다)
    Command command = input.poll();
    while (command != Command::None)
    {
        if (input.lastChar() != 0)
        {
            m_isImeWarning = false;   // 영문 글자가 들어왔다 = 한/영 키가 영문 상태
        }
        if (command == Command::Pause)
        {
            m_phase = PlayPhase::Paused;
            return SceneResult::Ongoing;
        }
        if (command == Command::Cancel)
        {
            openMenu();
            return SceneResult::Ongoing;
        }
        if (command == Command::Other)
        {
            handleOtherKey(input);
        }
        else
        {
            handleCommand(command);
        }
        if (m_phase != PlayPhase::Playing)
        {
            return SceneResult::Ongoing;
        }
        command = input.poll();
    }

    // 2. 게임 시간이 흐른다
    m_playTimeMs += dtMs;

    // 3. 시간 제한을 기믹·해동보다 먼저 본다: 시간이 다 된 프레임에 가속 알림이 뜨거나
    //    시간이 다 된 뒤에 고정된 박스로 목표를 채우는 일이 없게
    checkConditions();
    if (m_phase != PlayPhase::Playing)
    {
        return SceneResult::Ongoing;
    }

    // 4. 시간에 따라 움직이는 것들 (기믹·알림·튜토리얼·해동·남은 시간 경고)
    for (auto& gimmick : m_gimmicks)
    {
        gimmick->update(dtMs, *this);   // *this를 GimmickHost로 넘긴다
    }
    m_notices.update(dtMs);
    m_tutorial.update(dtMs);
    // 같은 프레임에 녹은 칸은 한 번으로 센다 (박스 하나의 칸은 같은 프레임에 녹는다).
    // 서로 다른 냉동 박스 둘을 한 프레임(약 16ms) 안에 고정하면 같이 녹아 한 번으로 세는 한계가 있다 (매우 드묾)
    if (m_board.updateThaw(dtMs) > 0)
    {
        applyDamage("냉동 박스 해동!");
    }
    warnTimeLeft();

    // 5. 자동 낙하. 낙하 간격이 지나면 한 칸 내린다 (원본: i % speed)
    m_dropTimerMs += dtMs;
    if (m_dropTimerMs >= m_dropIntervalMs)
    {
        m_dropTimerMs -= m_dropIntervalMs;   // 남은 시간은 버리지 않는다 (한 프레임은 최대 100ms라 두 칸이 한꺼번에 떨어지지 않는다)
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
            m_phase = PlayPhase::Playing;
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
    for (Command command = input.poll(); command != Command::None; command = input.poll())
    {
        switch (command)
        {
        case Command::Up:
            m_menu.moveUp();
            playSound(Sfx::Select);
            break;
        case Command::Down:
            m_menu.moveDown();
            playSound(Sfx::Select);
            break;
        case Command::Cancel:
        case Command::Pause:
            m_phase = m_menuReturnPhase;
            return SceneResult::Ongoing;
        case Command::Confirm:
            playSound(Sfx::Select);
            if (m_menu.index() == 1)   // 처음부터
            {
                if (m_menuReturnPhase != PlayPhase::Briefing)
                {
                    m_context.workLog().countRestart(m_day);   // 처음부터 = 재작업 1회 (시작 전 근무 안내에서 고르면 세지 않는다)
                }
                return SceneResult::Retry;
            }
            if (m_menu.index() == 2)   // 근무일 선택
            {
                return SceneResult::Back;   // 이 판은 기록하지 않고 근무일 선택으로
            }
            m_phase = m_menuReturnPhase;   // 계속하기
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

void PlayScene::openMenu()
{
    // 근무 안내에서 메뉴를 열었다가 "계속하기"를 고르면 안내로 돌아간다 (아직 시작 전)
    m_menuReturnPhase = m_phase == PlayPhase::Briefing ? PlayPhase::Briefing : PlayPhase::Playing;
    m_phase = PlayPhase::Menu;
    m_menu.select(0);
}

void PlayScene::advanceEffect(int dtMs)
{
    m_effectTimeMs += dtMs;
    if (m_phase == PlayPhase::Breaking && m_effectTimeMs >= kBreakFlashMs)
    {
        m_phase = PlayPhase::Playing;
        lockCurrent(LandingEvent::None);   // 깜빡임이 끝나면 ▒로 고정
    }
    else if (m_phase == PlayPhase::ClearingLines && m_effectTimeMs >= kLineClearMs)
    {
        finishLineClear();
    }
    else if (m_phase == PlayPhase::Finishing && m_effectTimeMs >= kFinishMs)
    {
        m_phase = PlayPhase::Result;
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
        // 시연용: 남은 목표를 채운 것으로 치고 바로 클리어 (설정에서 시연 모드를 켰을 때만)
        if (m_context.isDemoMode())
        {
            m_clearedLines = m_stage.clearCondition().targetLines();
            startClear();
        }
        break;
    case Command::DemoFail:
        if (m_context.isDemoMode())
        {
            startFail("적재 실패");
        }
        break;
    default:
        break;   // Enter 같은 키는 플레이 중에 쓰지 않는다
    }
}

void PlayScene::handleOtherKey(const InputHandler& input)
{
    if (input.lastKeyWasNonAscii())
    {
        m_isImeWarning = true;   // 한글 입력 상태에서 영문 키를 눌렀다 (P가 'ㅔ'로 들어온다)
        return;
    }
    const char key = input.lastChar();
    if (m_context.isDemoMode() && key >= '1' && key <= '9')
    {
        useDemoKey(key - '1');
    }
}

void PlayScene::useDemoKey(int index)
{
    // 시연 모드에서 특수 박스·기믹을 기다리지 않고 바로 보여 주는 키.
    // 어떤 박스·기믹인지는 몰라도 된다: 박스는 견본에서 만들고, 기믹은 가상 함수 triggerNow를 부른다
    const BoxFactory& factory = m_stage.boxFactory();
    if (index < factory.kindCount())
    {
        m_next = factory.create(index);
        notify("[시연] 다음 박스: " + m_next->kindName(), Color::Violet);
        return;
    }
    const int gimmickIndex = index - factory.kindCount();
    if (gimmickIndex < static_cast<int>(m_gimmicks.size()))
    {
        Gimmick& gimmick = *m_gimmicks[static_cast<std::size_t>(gimmickIndex)];
        notify("[시연] " + gimmick.name(), Color::Violet);
        gimmick.triggerNow(*this);
    }
}

std::string PlayScene::demoKeyGuide() const
{
    const BoxFactory& factory = m_stage.boxFactory();
    std::string guide = "시연 키 ";
    int key = 1;
    for (int i = 0; i < factory.kindCount() && key <= 9; ++i, ++key)
    {
        guide += "  " + std::to_string(key) + " " + factory.kind(i).kindName();
    }
    for (std::size_t i = 0; i < m_gimmicks.size() && key <= 9; ++i, ++key)
    {
        guide += "  " + std::to_string(key) + " " + m_gimmicks[i]->name();
    }
    return guide;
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

    // 원본은 벽 근처에서 회전하면 그냥 회전이 안 됐다. 걸리면 옆으로 밀어서 다시 시도한다
    for (int i = 0; i < kickCount; ++i)
    {
        const Point candidate = m_position + Point{kWallKicks[static_cast<std::size_t>(i)], 0};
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

    // 박스 종류마다 다른 반응: 파손주의는 깨지고, 중량은 주변을 누른다
    const Cell before = m_current->cell();
    const LandingEvent event = m_current->onHardDrop(distance);
    if (event == LandingEvent::Broken)
    {
        m_breakingGlyph = before.glyph;   // 깨지기 전 글자로 깜빡인 뒤 ▒로 고정한다
        applyDamage("파손!");
        m_phase = PlayPhase::Breaking;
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

    int crushed = 0;
    if (event == LandingEvent::Crush)
    {
        // 중량 박스가 세게 떨어짐: 바로 붙은 박스가 찌그러진다 (어느 칸인지는 게임판이 안다)
        crushed = m_board.crushAround(cells);
        if (crushed > 0)
        {
            applyDamage("중량 충격! " + std::to_string(crushed) + "칸 파손");
        }
    }

    m_clearingRows = m_board.findFullRows();
    if (!m_clearingRows.empty())
    {
        m_phase = PlayPhase::ClearingLines;
        m_effectTimeMs = 0;
        if (crushed == 0)
        {
            playSound(Sfx::Clear);   // 충격음(파손)이 났으면 출고음으로 덮지 않는다 (PlaySound는 한 번에 소리 하나)
        }
        return;
    }
    afterLock();
}

void PlayScene::finishLineClear()
{
    const std::vector<Board::Row> removed = m_board.clearRows(m_clearingRows);
    m_clearingRows.clear();
    m_phase = PlayPhase::Playing;

    const LineClearPay result = m_pay.payLines(removed, payMultiplier());
    m_clearedLines += result.lines;

    // 알림은 많아야 두 줄: 여러 단 출고 한 줄 + 보너스 한 줄 (알림 자리 3줄 안에서 서로 밀어내지 않게)
    if (result.lines >= 2)
    {
        notify(std::to_string(result.lines) + "단 동시 출고! +" + TextUtil::won(result.base), Color::White);
    }
    std::string bonus;
    if (result.safeBonus > 0)
    {
        bonus = "안전 적재 +" + TextUtil::won(result.safeBonus);
    }
    if (result.frozenBonus > 0)
    {
        bonus += (bonus.empty() ? "" : " · ") + std::string("냉동 묶음 +") + TextUtil::won(result.frozenBonus);
    }
    if (!bonus.empty())
    {
        notify(bonus, Color::Green);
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
    if (m_phase == PlayPhase::Playing)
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

    // 나올 자리가 이미 막혀 있으면 적재 실패. 나오자마자 게임판 안까지 걸치는 모양(막대)만 여기서 걸리고,
    // 나머지 모양은 게임판 위(y < 0)에 나오므로 내려오다 천장 위에서 고정될 때 lock이 실패를 알린다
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
    m_isNewRecord = m_context.workLog().record(m_day, DayResult{true, m_clearedLines, m_pay.pay(), m_pay.breaks()});
    m_notices.clear();   // 끝난 판 옆에 지난 알림이 남지 않게

    m_isCleared = true;
    m_resultTitle = std::to_string(m_day) + "일차 근무 완료!";
    m_resultLines = resultRows(bonus);
    m_phase = PlayPhase::Finishing;
    m_effectTimeMs = 0;
    playSound(Sfx::StageClear);
}

void PlayScene::startFail(const std::string& reason)
{
    m_isNewRecord = m_context.workLog().record(m_day, DayResult{false, m_clearedLines, m_pay.pay(), m_pay.breaks()});
    m_notices.clear();   // 끝난 판 옆에 지난 알림이 남지 않게

    m_isCleared = false;
    m_resultTitle = reason;
    m_resultLines = resultRows(0);
    m_phase = PlayPhase::Finishing;
    m_effectTimeMs = 0;
    playSound(Sfx::StageFail);
}

void PlayScene::applyDamage(const std::string& what)
{
    const int penalty = m_pay.applyBreak(payMultiplier());
    notify(what + " -" + TextUtil::won(penalty), Color::Red);
    playSound(Sfx::Break);
}

std::vector<std::string> PlayScene::resultRows(int bonus) const
{
    const int baseWage = m_isCleared ? m_stage.baseWage() : m_stage.baseWage() / 2;
    std::vector<std::string> rows;
    rows.push_back(resultRow("출고", std::to_string(m_clearedLines) + "단"));
    rows.push_back(resultRow("걸린 시간", TextUtil::formatElapsed(m_playTimeMs)));
    rows.push_back(resultRow("파손", std::to_string(m_pay.breaks()) + "회"));
    rows.push_back(resultRow(m_isCleared ? "기본급" : "기본급 절반", TextUtil::won(baseWage)));
    rows.push_back(resultRow("출고 수당", "+" + TextUtil::won(m_pay.earned())));   // 출고 + 안전 적재·냉동 묶음 보너스
    if (m_pay.penalty() > 0)
    {
        rows.push_back(resultRow("파손 감점", "-" + TextUtil::won(m_pay.penalty())));
    }
    if (bonus > 0)
    {
        rows.push_back(resultRow("조기 완료", "+" + TextUtil::won(bonus)));
    }
    const long long best = WorkLog::wage(m_context.workLog().day(m_day), m_stage.baseWage());
    rows.push_back(resultRow(m_isNewRecord ? "기록" : "최고 기록", m_isNewRecord ? "갱신!" : TextUtil::won(best)));
    rows.push_back(resultRow("오늘 일당", TextUtil::won(baseWage + m_pay.pay())));   // 마지막 줄 = 강조해서 그린다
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
    now.breaks = m_pay.breaks();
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
    m_context.sound().play(sfx);
}

int PlayScene::dropIntervalMs() const
{
    return m_dropIntervalMs;
}

void PlayScene::setDropIntervalMs(int intervalMs)
{
    m_dropIntervalMs = intervalMs;
}
