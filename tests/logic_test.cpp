// 화면, 키보드 없이 게임 규칙만 검사하는 시험 (main이 따로 있어서 src 밖에 둔다)
// Windows (VS 개발자 명령 프롬프트, 프로젝트 폴더에서, 한 줄로 이어서 입력):
//   cl /std:c++17 /W4 /EHsc /permissive- /utf-8 /I src tests\logic_test.cpp src\board\*.cpp src\box\*.cpp src\stage\*.cpp
//      src\gimmick\*.cpp src\play\*.cpp src\story\*.cpp src\sound\*.cpp src\common\*.cpp src\input\InputHandler.cpp
//      src\scene\MenuCursor.cpp src\render\TextUtil.cpp src\render\ScreenBuffer.cpp src\render\TextEffect.cpp
//      src\render\Renderer.cpp winmm.lib /Fe:logic_test.exe
// macOS/Linux (프로젝트 폴더에서, 한 줄로 이어서 입력):
//   clang++ -std=c++17 -I src tests/logic_test.cpp src/board/*.cpp src/box/*.cpp src/stage/*.cpp src/gimmick/*.cpp
//       src/play/*.cpp src/story/*.cpp src/sound/*.cpp src/common/*.cpp src/input/InputHandler.cpp src/scene/MenuCursor.cpp
//       src/render/TextUtil.cpp src/render/ScreenBuffer.cpp src/render/TextEffect.cpp src/render/Renderer.cpp -o logic_test && ./logic_test
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "board/Board.h"
#include "box/BoxFactory.h"
#include "box/FragileBox.h"
#include "box/FrozenBox.h"
#include "box/HeavyBox.h"
#include "box/NormalBox.h"
#include "gimmick/ConveyorRushGimmick.h"
#include "gimmick/SupervisorGimmick.h"
#include "input/InputHandler.h"
#include "play/NoticeBoard.h"
#include "play/PayKeeper.h"
#include "play/TutorialGuide.h"
#include "render/Renderer.h"
#include "render/ScreenBuffer.h"
#include "render/TextEffect.h"
#include "render/TextUtil.h"
#include "scene/MenuCursor.h"
#include "stage/BreakLimitCondition.h"
#include "stage/LineCountCondition.h"
#include "stage/Stage.h"
#include "stage/TimeLimitCondition.h"
#include "story/Ranking.h"
#include "story/Script.h"
#include "story/WorkLog.h"

using namespace std;

static int g_failed = 0;
static int g_passed = 0;

static void check(bool condition, const string& what)
{
    if (condition)
    {
        ++g_passed;
    }
    else
    {
        ++g_failed;
        cout << "  FAIL: " << what << '\n';
    }
}

static StageProgress progressOf(int lines, int elapsedMs)
{
    StageProgress p;
    p.clearedLines = lines;
    p.elapsedMs = elapsedMs;
    return p;
}

static void fillRow(Board& board, int y, int exceptX = -1)
{
    for (int x = 0; x < Board::kWidth; ++x)
    {
        if (x != exceptX)
        {
            board.lock({Point{x, y}}, Cell{CellKind::Normal, Color::Gray});
        }
    }
}

static void testBoard()
{
    cout << "[Board]\n";
    Board board;
    check(board.isFree({0, 0}) && board.isFree({11, 19}), "빈 게임판은 모든 칸이 비어 있다");
    check(board.isFree({5, -3}), "게임판 위쪽 밖은 지나갈 수 있는 빈 공간");
    check(!board.isFree({-1, 5}) && !board.isFree({12, 5}) && !board.isFree({3, 20}), "좌우 벽·바닥은 막혀 있다");

    bool threw = false;
    try { board.at({0, -1}); } catch (const exception&) { threw = true; }
    check(threw, "at()은 게임판 밖에서 예외");

    check(!board.lock({Point{4, -1}, Point{4, 0}}, Cell{CellKind::Normal, Color::Red}), "위쪽 밖에 걸린 채 고정 → 적재 실패(false)");
    check(board.isFree({4, 0}), "적재 실패면 아무 칸도 고정하지 않는다");

    // 아래에서 1번째(19)와 3번째(17) 줄만 꽉 채우고, 18번째 줄은 한 칸 비운다
    fillRow(board, 19);
    fillRow(board, 18, 5);
    fillRow(board, 17);
    const vector<int> full = board.findFullRows();
    check(full == vector<int>({17, 19}), "떨어져 있는 꽉 찬 줄 두 개를 찾는다");

    const vector<Board::Row> removed = board.clearRows(full);
    check(removed.size() == 2, "지운 줄 내용 두 개를 돌려준다");
    check(board.at({5, 19}).isEmpty() && !board.at({0, 19}).isEmpty(), "비어 있던 18번 줄이 맨 아래로 내려온다");
    check(board.findFullRows().empty() && board.topFilledRow() == 19, "지운 뒤에는 꽉 찬 줄이 없다");

    // 냉동 칸 해동
    Board cold;
    cold.lock({Point{0, 19}, Point{1, 19}}, Cell{CellKind::Frozen, Color::DarkSkyBlue, "▤", 1000});
    cold.lock({Point{2, 19}}, Cell{CellKind::Frozen, Color::DarkSkyBlue, "▤", 0});
    check(cold.updateThaw(999) == 0 && cold.at({0, 19}).kind == CellKind::Frozen, "녹는 시간 전에는 냉동 그대로");
    check(cold.updateThaw(1) == 2 && cold.at({1, 19}).kind == CellKind::Broken, "시간이 다 되면 두 칸 모두 ▒로");
    check(cold.updateThaw(100000) == 0 && cold.at({2, 19}).kind == CellKind::Frozen, "녹는 시간 0 = 녹지 않는 냉동");

    // 중량 박스 충격: 붙어 있는 칸만, 자기 칸, 빈칸, 이미 깨진 칸은 그대로
    Board heavy;
    heavy.lock({Point{3, 19}, Point{5, 19}, Point{4, 17}}, Cell{CellKind::Normal, Color::Red});
    heavy.lock({Point{7, 19}}, brokenCell());
    const vector<Point> heavyCells = {Point{4, 18}, Point{4, 19}};
    heavy.lock(heavyCells, Cell{CellKind::Heavy, Color::DarkYellow});
    check(heavy.crushAround(heavyCells) == 3, "중량 박스 위·양옆 3칸이 깨진다");
    check(heavy.at({3, 19}).kind == CellKind::Broken && heavy.at({4, 19}).kind == CellKind::Heavy, "중량 박스 자신은 깨지지 않는다");
    check(heavy.crushAround(heavyCells) == 0, "이미 깨진 칸은 다시 세지 않는다");
}

static void testBoxes()
{
    cout << "[Shape / Box / BoxFactory]\n";
    for (int s = 0; s < kShapeCount; ++s)
    {
        for (int r = 0; r < kRotationCount; ++r)
        {
            check(ShapeTable::cells(static_cast<ShapeType>(s), r).size() == 4, "모든 모양·회전은 4칸");
        }
    }
    check(ShapeTable::nextRotation(0) == 3, "↑ = 시계 방향: ㅓ(0) → ㅗ(3)");

    NormalBox box(ShapeType::O);
    check(box.cellsAt({4, -3}).front() == Point{4, -3}, "cellsAt은 origin만큼 옮긴 좌표");
    check(box.cell().kind == CellKind::Normal && box.cell().color == Color::Blue, "일반 O 박스는 파랑 ■");
    check(box.onHardDrop(10) == LandingEvent::None, "일반 박스는 하드드롭해도 아무 일 없음");

    FragileBox fragile(ShapeType::I);
    check(fragile.onHardDrop(1) == LandingEvent::None, "파손주의: 1칸 하드드롭은 괜찮다");
    check(fragile.onHardDrop(2) == LandingEvent::Broken && fragile.cell().kind == CellKind::Broken, "2칸 이상이면 깨져서 ▒");

    FrozenBox frozen(ShapeType::T, 45000);
    check(frozen.cell().thawLeftMs == 45000 && frozen.description().find("45초") != string::npos, "냉동 칸에 녹는 시간이 적힌다");

    HeavyBox heavyBox(ShapeType::L);
    check(!heavyBox.canRotate() && box.canRotate(), "중량 박스만 회전 불가");
    check(heavyBox.onHardDrop(1) == LandingEvent::None && heavyBox.onHardDrop(2) == LandingEvent::Crush, "중량: 2칸 이상 하드드롭이면 충격");

    check(string(box.cell().glyph) == "■" && string(fragile.cell().glyph) == "▒", "칸 글자는 박스가 정한다 (깨진 파손주의는 ▒)");

    // 견본 복제: 같은 종류, 같은 설정의 새 박스를 다른 모양으로
    const FrozenBox frozenPrototype(ShapeType::T, 30000);
    const unique_ptr<Box> frozenCopy = frozenPrototype.clone(ShapeType::I);
    check(frozenCopy->shape() == ShapeType::I && frozenCopy->cell().thawLeftMs == 30000 && frozenCopy->kindName() == "냉동",
          "clone: 녹는 시간은 같고 모양만 새로");
    check(fragile.clone(ShapeType::O)->cell().kind == CellKind::Fragile, "clone: 깨진 견본에서 만들어도 새 박스는 안 깨진 상태");

    srand(42);
    vector<BoxChance> stickBoxes;
    stickBoxes.push_back(BoxChance{make_unique<NormalBox>(ShapeType::T), 100});
    BoxFactory sticks(100, move(stickBoxes));
    vector<BoxChance> fragileBoxes;
    fragileBoxes.push_back(BoxChance{make_unique<NormalBox>(ShapeType::T), 0});   // 비율 0 → 버린다
    fragileBoxes.push_back(BoxChance{make_unique<FragileBox>(ShapeType::T), 100});
    BoxFactory fragileOnly(0, move(fragileBoxes));
    bool allI = true;
    bool allFragile = true;
    for (int i = 0; i < 100; ++i)
    {
        allI = allI && sticks.create()->shape() == ShapeType::I;
        const auto b = fragileOnly.create();
        allFragile = allFragile && b->kindName() == "파손주의" && b->shape() != ShapeType::I;
    }
    check(allI, "막대 확률 100% → 항상 막대");
    check(allFragile && fragileOnly.kindCount() == 1, "막대 0%, 비율 0인 견본은 버린다 → 막대 없이 모두 파손주의");

    bool threw = false;
    vector<BoxChance> zero;
    zero.push_back(BoxChance{make_unique<NormalBox>(ShapeType::T), 0});
    try { BoxFactory bad(10, move(zero)); } catch (const invalid_argument&) { threw = true; }
    check(threw, "비율 합 0 → 예외");

    vector<BoxChance> mixedBoxes;
    mixedBoxes.push_back(BoxChance{make_unique<NormalBox>(ShapeType::T), 55});
    mixedBoxes.push_back(BoxChance{make_unique<FragileBox>(ShapeType::T), 15});
    mixedBoxes.push_back(BoxChance{make_unique<FrozenBox>(ShapeType::T, 30000), 0});
    mixedBoxes.push_back(BoxChance{make_unique<HeavyBox>(ShapeType::T), 15});
    BoxFactory mixed(20, move(mixedBoxes));
    check(mixed.kindCount() == 3 && mixed.kind(2).kindName() == "중량", "비율이 0인 종류(냉동)는 빠진다");
    const unique_ptr<Box> chosen = mixed.create(2);
    check(chosen->kindName() == "중량" && !chosen->canRotate(), "create(번호): 그 견본과 같은 종류를 만든다 (시연 키)");
    threw = false;
    try { mixed.kind(3); } catch (const out_of_range&) { threw = true; }
    check(threw, "없는 종류 번호 → 예외");
}

static void testText()
{
    cout << "[TextUtil / TextEffect]\n";
    check(TextUtil::formatNumber(1234567) == "1,234,567" && TextUtil::formatNumber(-1500) == "-1,500", "천 단위 쉼표");
    check(TextUtil::won(12345) == "12,345원", "금액 = 쉼표 + 원");
    check(TextUtil::displayWidth("가a■") == 5, "한글·■는 2열, ASCII는 1열");
    check(TextUtil::padLeft("12", 5) == "   12", "오른쪽 정렬");
    check(TextUtil::formatClock(134000) == "02:14" && TextUtil::formatClock(400) == "00:01", "남은 시간 mm:ss, 1초 미만은 올림");
    check(TextUtil::formatElapsed(83900) == "01:23", "지난 시간 mm:ss, 버림");
    const vector<string> wrapped = TextUtil::wrap("가나 다라 마바", 9);
    check(wrapped.size() == 2 && wrapped[0] == "가나 다라" && wrapped[1] == "마바", "띄어쓰기 기준으로 화면 폭에 맞춰 줄바꿈");

    TextEffect typer(30);
    typer.start("가나a");
    typer.update(30);
    check(typer.visibleText() == "가", "30ms에 한 글자 (한글을 반으로 자르지 않음)");
    typer.update(60);
    check(typer.visibleText() == "가나a" && typer.isFinished(), "다 나오면 끝");
}

static void testConditions()
{
    cout << "[ClearCondition / Stage]\n";
    LineCountCondition five(5);
    check(!five.isCleared(progressOf(4, 0)) && five.isCleared(progressOf(7, 0)), "목표를 넘겨도 클리어 (원본 == 버그 수정)");
    check(five.remainingLines(progressOf(7, 0)) == 0 && !five.hasTimeLimit(), "남은 단은 0 아래로 안 내려감, 시간 제한 없음");
    check(five.clearBonus(progressOf(5, 10000)) == 0 && five.bonusRule().empty(), "기준 시간이 없으면 조기 완료 수당 없음");

    LineCountCondition par(5, 90000);
    check(par.clearBonus(progressOf(5, 30500)) == 59 * 200, "기준 90초, 30.5초에 끝내면 남은 59초 × 200원");
    check(par.clearBonus(progressOf(5, 60000)) < par.clearBonus(progressOf(5, 30000)), "빨리 끝낼수록 수당이 많다");
    check(par.clearBonus(progressOf(5, 95000)) == 0, "기준 시간을 넘기면 0원");
    check(par.describe() == "5단 적재" && par.bonusRule().find("1분 30초") != string::npos, "목표·수당 규칙 설명");

    TimeLimitCondition timed(make_unique<LineCountCondition>(10), 180000);
    check(timed.isCleared(progressOf(10, 179000)), "제한 시간 안에 10단 → 클리어");
    check(timed.isFailed(progressOf(9, 180000)) && timed.failReason(progressOf(9, 180000)) == "시간 초과", "180초에 9단 → 시간 초과");
    check(!timed.isCleared(progressOf(10, 180000)) && timed.isFailed(progressOf(10, 180000)),
          "시간이 끝난 순간 10단 → 클리어 아니면 실패 (판이 안 끝나던 버그)");
    check(timed.timeLeftMs(progressOf(0, 46000)) == 134000, "남은 시간 = 제한 - 경과");
    check(timed.clearBonus(progressOf(10, 46500)) == 133 * 200, "남은 초(버림) × 200원");
    check(timed.describe() == "3분 안에 10단 적재", "제한 시간 조건 설명은 안쪽 조건 설명을 감싼다");

    const vector<Stage> stages = createStoryStages();
    check(stages.size() == 4 && stages[0].title() == "1일차 · 첫 출근", "스토리 4일");
    check(stages[2].createGimmicks().size() == 2, "3일차 기믹 2개 (견본을 복제)");
    check(stages[3].clearCondition().hasTimeLimit(), "4일차는 제한 시간");
    check(stages[1].boxFactory().kindCount() == 3 && stages[2].boxFactory().kindCount() == 4, "2일차 박스 3종, 3일차부터 중량까지 4종");

    // 벽 색은 그날 나오는 칸 색과 겹치지 않는다
    bool wallsStandOut = true;
    for (const Stage& stage : stages)
    {
        const BoxFactory& factory = stage.boxFactory();
        for (int k = 0; k < factory.kindCount(); ++k)
        {
            for (int s = 0; s < kShapeCount; ++s)   // 일반 박스는 모양마다 색이 다르다
            {
                if (factory.kind(k).clone(static_cast<ShapeType>(s))->cell().color == stage.wallColor())
                {
                    wallsStandOut = false;
                }
            }
        }
        if (factory.kindCount() > 1 && brokenCell().color == stage.wallColor())
        {
            wallsStandOut = false;   // 특수 박스가 나오는 날은 깨진 칸(▒)도 생긴다
        }
    }
    check(wallsStandOut, "벽 색은 그날 나오는 박스·깨진 칸 색과 겹치지 않는다");

    BreakLimitCondition claim(make_unique<LineCountCondition>(15, 210000), 5);
    StageProgress fiveBreaks = progressOf(15, 100000);
    fiveBreaks.breaks = 5;
    check(claim.isCleared(fiveBreaks) && !claim.isFailed(fiveBreaks), "파손 5회까지는 목표를 채우면 클리어");
    StageProgress sixBreaks = fiveBreaks;
    sixBreaks.breaks = 6;
    check(!claim.isCleared(sixBreaks) && claim.isFailed(sixBreaks) && claim.failReason(sixBreaks) == "파손 클레임",
          "6회째 파손이면 클레임(실패)");
    check(claim.describe() == "15단 적재 (파손 5회까지)" && claim.breakLimit() == 5 && claim.targetLines() == 15,
          "설명·한도·목표: 안쪽 조건을 감싼다");
    check(claim.clearBonus(progressOf(15, 200000)) == 10 * 200 && !claim.hasTimeLimit(), "조기 완료 수당·시간 제한은 안쪽 조건 그대로");
    check(stages[2].clearCondition().breakLimit() == 5 && stages[0].clearCondition().breakLimit() == 0 && timed.breakLimit() == 0,
          "3일차 파손 한도 5회, 1일차는 없음 (제한 시간 조건은 안쪽 조건의 한도를 전한다)");
    check(stages[2].clearCondition().targetLines() == 12, "3일차 목표 12단");

    // 4일차: 제한 시간 조건을 파손 한도로 한 번 더 감싼다
    const ClearCondition& lastDay = stages[3].clearCondition();
    check(lastDay.hasTimeLimit() && lastDay.breakLimit() == 3 && lastDay.targetLines() == 10
              && lastDay.describe() == "3분 안에 10단 적재 (파손 3회까지)",
          "4일차: 3분 안에 10단 + 파손 3회까지");
    StageProgress fourBreaks = progressOf(10, 100000);
    fourBreaks.breaks = 4;
    check(lastDay.isFailed(fourBreaks) && lastDay.failReason(fourBreaks) == "파손 클레임", "4일차 4회째 파손이면 클레임");
    StageProgress threeBreaks = fourBreaks;
    threeBreaks.breaks = 3;
    check(lastDay.isCleared(threeBreaks) && !lastDay.isFailed(threeBreaks), "4일차 파손 3회까지는 목표를 채우면 클리어");
    check(lastDay.isFailed(progressOf(5, 180000)) && lastDay.failReason(progressOf(5, 180000)) == "시간 초과",
          "4일차 시간 초과도 그대로");
    check(stages[3].gimmicks()[0]->description().find("20초") == 0, "4일차 컨베이어 가속 20초마다");
    check(stages[2].gimmicks()[1]->name() == "반장 순찰", "기믹 견본은 이름을 알려 준다");
}

// 기믹 테스트용 가짜 창구: 화면, 소리 대신 기록만 남긴다
class FakeHost : public GimmickHost
{
public:
    void notify(const string& text, Color) override { notices.push_back(text); }
    void playSound(Sfx) override {}
    int dropIntervalMs() const override { return interval; }
    void setDropIntervalMs(int value) override { interval = value; }

    vector<string> notices;
    int interval = 500;
};

static void advance(Gimmick& gimmick, FakeHost& host, int totalMs)
{
    for (int t = 0; t < totalMs; t += 15)
    {
        gimmick.update(15, host);
    }
}

static void testGimmicks()
{
    cout << "[Gimmick]\n";
    FakeHost host;
    ConveyorRushGimmick rush(30000);
    advance(rush, host, 29000);
    check(host.interval == 500 && rush.level() == 1, "30초 전에는 그대로");
    advance(rush, host, 1015);
    check(host.interval == 450 && rush.level() == 2, "30초마다 ×0.9 (500 → 450)");
    host.interval = 260;
    advance(rush, host, 30000);
    check(host.interval == 250, "최소 250ms 아래로는 안 내려간다");

    FakeHost host2;
    SupervisorGimmick boss;
    advance(boss, host2, 38000);
    check(!host2.notices.empty() && host2.notices.back() == "반장님 오신다!", "37초: 3초 전 예고");
    advance(boss, host2, 3000);
    check(boss.isPatrolling() && boss.payMultiplier() == 2, "40초: 순찰 시작, 배율 2");
    advance(boss, host2, 15000);
    check(!boss.isPatrolling() && boss.payMultiplier() == 1, "15초 뒤 순찰 끝");

    const size_t before = host2.notices.size();
    advance(boss, host2, 36000);
    check(host2.notices.size() == before, "순찰이 끝나고 37초 안에는 다시 안 온다 (다음 순찰까지 40~60초)");
    advance(boss, host2, 21100);
    check(host2.notices.size() > before, "57초 안에는 다음 순찰 예고가 온다");

    auto copy = rush.clone();
    check(copy->hudLine().text.find("1단계") != string::npos, "clone()은 처음 상태(1단계)로 새로 만든다");

    FakeHost host3;
    ConveyorRushGimmick rush2(30000);
    rush2.triggerNow(host3);
    check(host3.interval == 450 && rush2.level() == 2, "시연 키: 기다리지 않고 바로 한 단계 가속");
    FakeHost host4;
    SupervisorGimmick boss2;
    boss2.triggerNow(host4);
    advance(boss2, host4, 15);
    check(!host4.notices.empty() && host4.notices.back() == "반장님 오신다!", "시연 키: 바로 순찰 예고");
    advance(boss2, host4, 3000);
    check(boss2.isPatrolling(), "예고 3초 뒤 순찰 시작");
}

static Board::Row makeRow(int fragile, int frozen)
{
    Board::Row row{};
    int x = 0;
    for (int i = 0; i < fragile; ++i)
    {
        row[x++] = Cell{CellKind::Fragile, Color::DarkRed};
    }
    for (int i = 0; i < frozen; ++i)
    {
        row[x++] = Cell{CellKind::Frozen, Color::DarkSkyBlue};
    }
    while (x < Board::kWidth)
    {
        row[x++] = Cell{CellKind::Normal, Color::Red};
    }
    return row;
}

static void testPayAndLog()
{
    cout << "[PayKeeper / WorkLog]\n";
    PayKeeper pay;
    check(pay.payLines({makeRow(0, 0)}, 1).base == 1000, "1단 = 1,000원");
    const LineClearPay bonus = pay.payLines({makeRow(3, 4), makeRow(0, 3)}, 2);
    check(bonus.base == 6000 && bonus.safeBonus == 300 && bonus.frozenBonus == 1500, "순찰 중 2단: 배율은 출고 수당에만, 보너스는 그대로");
    check(pay.applyBreak(1) == 500 && pay.pay() == 1000 + 7800 - 500, "파손 -500원");
    PayKeeper low;
    check(low.applyBreak(2) == 1000 && low.pay() == 0 && low.breaks() == 1, "감점은 늘 규칙 금액, 하루 수당은 0원 아래로 안 내려가고 파손 횟수는 센다");
    PayKeeper breakFirst;
    breakFirst.applyBreak(1);
    breakFirst.payLines({makeRow(0, 0)}, 1);
    PayKeeper lineFirst;
    lineFirst.payLines({makeRow(0, 0)}, 1);
    lineFirst.applyBreak(1);
    check(breakFirst.pay() == 500 && lineFirst.pay() == 500, "파손과 출고의 순서가 달라도 일당이 같다");

    WorkLog log(4);
    check(log.isUnlocked(1) && !log.isUnlocked(2), "처음엔 1일차만 열림");
    log.record(1, DayResult{false, 2, 3000, 1});
    log.record(1, DayResult{true, 5, 2000, 0});
    check(log.day(1).cleared && log.day(1).pay == 2000 && log.isUnlocked(2), "클리어한 판이 실패한 판보다 우선, 다음 날 열림");
    check(WorkLog::wage(log.day(1), 80000) == 82000, "클리어 일당 = 기본급 + 수당");
    WorkLog failed(1);
    failed.record(1, DayResult{false, 2, 3000, 0});
    check(WorkLog::wage(failed.day(1), 80000) == 43000, "실패만 한 날 = 기본급 절반 + 수당");
    check(log.ending() == Ending::C, "4일 다 못 끝내면 엔딩 C");
    for (int day = 2; day <= 4; ++day)
    {
        log.record(day, DayResult{true, 10, 30000, 1});
    }
    check(log.totalPay() == 92000 && log.ending() == Ending::B, "모두 클리어했지만 수당 100,000원 미만 → 엔딩 B");
    log.record(4, DayResult{true, 10, 40000, 1});
    check(log.ending() == Ending::A, "모두 클리어 + 수당 100,000원 이상 + 파손 6회 이하 → 엔딩 A");
    check(log.playedDays() == 4 && WorkLog(4).playedDays() == 0, "근무한 날 수 (정산서에 나오는 날)");

    TutorialGuide guide(true, 5);
    check(guide.currentTip().find("옮겨") != string::npos, "첫 팁은 좌우 이동");
    NoticeBoard board;
    board.post("a", Color::Red);
    board.post("b", Color::Red);
    board.post("c", Color::Red);
    board.post("d", Color::Red);
    check(board.notices().size() == 3 && board.notices().front().text == "b", "알림은 최근 3개만");
    board.update(2000);
    check(board.notices().empty(), "2초 뒤 사라진다");
}

static void testRanking()
{
    cout << "[Ranking]\n";
    const string path = "ranking_test.txt";   // 실행한 폴더에 만들었다가 지운다
    {
        ofstream file(path);
        file << "KIM 300000 B\n";
        file << "broken line\n";             // 잘못된 줄은 버린다
        file << "LEE 500000 A\n";            // 순서가 틀려도 일당 순으로 놓인다
        file << "PARK -5 C\n";               // 음수 일당도 버린다
        file << "한글 1000 C\n";             // 영문, 숫자가 아닌 이름도 버린다
    }
    Ranking ranking(path);
    check(ranking.entries().size() == 2 && ranking.entries()[0].name == "LEE", "읽을 수 있는 줄만, 일당 많은 순");
    check(ranking.add(RankEntry{"CHOI", 400000, Ending::A}) == 1, "새 기록이 들어간 순위(0부터)를 돌려준다");

    bool threw = false;
    try { ranking.add(RankEntry{"TOOLONGNAME", 1, Ending::C}); } catch (const invalid_argument&) { threw = true; }
    check(threw && !Ranking::isValidName("") && Ranking::isValidName("Kim2"), "이름은 영문·숫자 1~8글자");

    Ranking reloaded(path);
    check(reloaded.entries().size() == 3 && reloaded.entries()[1].name == "CHOI" && !ranking.hasSaveError(), "파일에 저장되어 다시 읽힌다");
    for (int i = 0; i < 12; ++i)
    {
        reloaded.add(RankEntry{"P" + to_string(i), 600000 + i, Ending::B});
    }
    check(reloaded.entries().size() == Ranking::kMaxEntries && reloaded.add(RankEntry{"LAST", 1, Ending::C}) == -1, "10명까지, 10위 밖이면 -1");
    remove(path.c_str());

    {
        ofstream file(path);
        file << "\xEF\xBB\xBF" << "BOM 900000 A\n";   // BOM이 있어도 첫 줄을 읽는다
        file << "TWO 700000 AB\n";                    // 엔딩 칸이 한 글자가 아님 → 버린다
        file << "EXTRA 800000 B more\n";              // 뒤에 칸이 더 있음 → 버린다
    }
    Ranking bom(path);
    check(bom.entries().size() == 1 && bom.entries()[0].name == "BOM", "BOM이 붙은 첫 줄은 읽고, 엔딩 칸이 이상하거나 칸이 남는 줄은 버린다");
    remove(path.c_str());

    Ranking missing("no_such_dir/ranking.txt");
    check(missing.entries().empty(), "파일이 없으면 빈 랭킹");
    missing.add(RankEntry{"ME", 1, Ending::C});
    check(missing.hasSaveError() && missing.entries().size() == 1, "저장에 실패해도 메모리에는 남는다");
}

static void testScript()
{
    cout << "[Script]\n";
    bool ok = true;
    try { Script::validate(4); } catch (const exception&) { ok = false; }
    check(ok, "4일치 시작·클리어·실패 대사와 엔딩 3종이 모두 있다");
    bool threw = false;
    try { Script::validate(5); } catch (const runtime_error&) { threw = true; }
    check(threw, "대사가 없는 날이 있으면 시작할 때 예외");
    check(Script::forDay(1, StoryMoment::Start).size() == 8, "1일차 시작 대사 8줄");
    check(Script::hintsForDay(4).size() == 2, "날마다 공략이 있다 (validate가 폭도 검사)");
}

// drawBlock 시험용 가짜 출력 장치 (ScreenBuffer에 쓴다)
class FakeRenderer : public Renderer
{
public:
    FakeRenderer() : m_screen(kScreenWidth, kScreenHeight) {}

    void clear() override { m_screen.clear(); }
    void drawText(Point pos, const string& text, Color color) override { m_screen.putText(pos, text, color); }
    void present() override {}
    int glyphColumns(const string& text) const override
    {
        int columns = 0;
        for (std::size_t i = 0; i < text.length(); i += ScreenBuffer::glyphBytes(text, i))
        {
            columns += m_screen.columnsAt(text, i);
        }
        return columns;
    }

    ScreenBuffer& screen() { return m_screen; }

private:
    ScreenBuffer m_screen;
};

static void testInputAndScreen()
{
    cout << "[InputHandler / ScreenBuffer / Renderer / MenuCursor]\n";
    check(InputHandler::translate(0xE0, 0x48) == Command::Up && InputHandler::translate(0xE0, 0x50) == Command::Down, "방향키 ↑↓ (0xE0 + 키 코드)");
    check(InputHandler::translate(0xE0, 0x4B) == Command::Left && InputHandler::translate(0x00, 0x4D) == Command::Right,
          "←는 0xE0, 숫자 패드 →는 0x00 다음에 키 코드가 온다");
    check(InputHandler::translate(0xE0, 0x47) == Command::Other, "Home 같은 그 밖의 확장 키는 Other");
    check(InputHandler::translate(' ', 0) == Command::Drop && InputHandler::translate('\r', 0) == Command::Confirm
              && InputHandler::translate('\n', 0) == Command::Confirm,
          "Space = 바로 내리기, Enter(\\r, 터미널은 \\n) = 확인");
    check(InputHandler::translate(27, 0) == Command::Cancel && InputHandler::translate(8, 0) == Command::Backspace
              && InputHandler::translate(127, 0) == Command::Backspace,
          "Esc, Backspace(Windows 8, 터미널 127)");
    check(InputHandler::translate('p', 0) == Command::Pause && InputHandler::translate('P', 0) == Command::Pause, "P는 대소문자 모두 일시정지");
    check(InputHandler::translate('c', 0) == Command::DemoClear && InputHandler::translate('F', 0) == Command::DemoFail, "C·F = 시연 키");
    check(InputHandler::translate('1', 0) == Command::Other && InputHandler::translate('x', 0) == Command::Other,
          "숫자·그 밖의 글자는 Other (어떤 글자인지는 lastChar로)");

    ScreenBuffer screen(10, 3);
    check(screen.getWidth() == 10 && screen.getHeight() == 3, "화면 크기");
    screen.putText(Point{0, 0}, "가a", Color::White);
    check(screen.isWideAt(Point{0, 0}) && screen.at(Point{1, 0}).isTail() && screen.at(Point{2, 0}).getGlyph() == "a",
          "한글은 2열(오른쪽은 꼬리 칸), ASCII는 1열");
    screen.putText(Point{1, 0}, "b", Color::White);
    check(screen.at(Point{0, 0}).getGlyph() == " " && screen.at(Point{1, 0}).getGlyph() == "b", "2열 글자의 오른쪽 절반을 덮으면 왼쪽 절반은 빈칸");
    screen.putText(Point{9, 1}, "가", Color::White);
    check(screen.at(Point{9, 1}).getGlyph() == " ", "오른쪽 끝에 반만 걸치는 2열 글자는 찍지 않는다");
    screen.putText(Point{8, 2}, "ab", Color::White);
    check(screen.at(Point{8, 2}).getGlyph() == "a" && screen.at(Point{9, 2}).getGlyph() == " ", "오른쪽 아래 끝 칸은 비운다 (콘솔이 한 줄 밀리지 않게)");
    screen.setNarrowGlyphs({"■"});
    screen.putText(Point{0, 1}, "■■", Color::White);
    check(screen.columnsAt("■", 0) == 1 && screen.at(Point{1, 1}).getGlyph() == "■" && screen.columnsAt("가", 0) == 2,
          "1열로 잰 기호는 한 칸씩 놓이고, 한글은 그대로 2열");
    bool threw = false;
    try { static_cast<void>(screen.at(Point{10, 0})); } catch (const out_of_range&) { threw = true; }
    check(threw, "화면 밖 좌표는 예외");

    FakeRenderer renderer;
    renderer.screen().setNarrowGlyphs({"■"});
    renderer.drawBlock(Point{0, 0}, "■", Color::Yellow);
    check(renderer.screen().at(Point{0, 0}).getGlyph() == "■" && renderer.screen().at(Point{0, 0}).getColor() == Color::Yellow
              && renderer.screen().at(Point{1, 0}).getGlyph() == " ",
          "1열 기호는 칸마다 한 번만 찍고 남은 열은 빈칸 (\"■■\"처럼 한 칸이 두 칸으로 보이지 않게)");
    renderer.screen().setNarrowGlyphs({});
    renderer.drawBlock(Point{2, 0}, "▤", Color::DarkSkyBlue);
    check(renderer.screen().isWideAt(Point{2, 0}) && renderer.screen().at(Point{2, 0}).getGlyph() == "▤",
          "2열 기호는 하나로 칸을 다 채운다 (옛 콘솔 + 한글 글꼴)");
    renderer.drawBlock(Point{0, 0}, "  ", Color::Blue);
    check(renderer.screen().at(Point{0, 0}).getGlyph() == " " && renderer.screen().at(Point{1, 0}).getGlyph() == " ",
          "빈칸(\"  \")은 칸을 비운다");

    MenuCursor menu(3);
    menu.moveUp();
    check(menu.index() == 2 && menu.isLast(), "맨 위에서 ↑ → 맨 아래로");
    menu.moveDown();
    check(menu.index() == 0, "맨 아래에서 ↓ → 맨 위로");
    threw = false;
    try { MenuCursor empty(0); } catch (const invalid_argument&) { threw = true; }
    check(threw, "항목이 없는 메뉴는 만들 수 없다");
}

int main()
{
    testBoard();
    testBoxes();
    testText();
    testConditions();
    testGimmicks();
    testPayAndLog();
    testRanking();
    testScript();
    testInputAndScreen();

    cout << "\npassed " << g_passed << ", failed " << g_failed << '\n';
    return g_failed == 0 ? 0 : 1;
}
