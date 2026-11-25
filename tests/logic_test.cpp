// 화면·키보드 없이 게임 규칙만 검사하는 테스트.
// src 밖에 두는 이유: main()이 하나 더 있어서 게임 빌드(src 전체)에 섞이면 안 되기 때문이다.
//
// macOS·Linux (프로젝트 폴더에서):
//   clang++ -std=c++17 -I src tests/logic_test.cpp src/board/*.cpp src/box/*.cpp src/stage/*.cpp src/gimmick/*.cpp \
//       src/play/*.cpp src/story/*.cpp src/sound/*.cpp src/common/*.cpp src/render/TextUtil.cpp \
//       src/render/ScreenBuffer.cpp src/render/TextEffect.cpp -o build/logic_test && ./build/logic_test
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "board/Board.h"
#include "box/BoxFactory.h"
#include "box/FragileBox.h"
#include "box/NormalBox.h"
#include "gimmick/ConveyorRushGimmick.h"
#include "gimmick/SupervisorGimmick.h"
#include "play/NoticeBoard.h"
#include "play/ScoreKeeper.h"
#include "play/TutorialGuide.h"
#include "render/TextEffect.h"
#include "render/TextUtil.h"
#include "stage/LineCountCondition.h"
#include "stage/Stage.h"
#include "stage/TimeLimitCondition.h"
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

    srand(42);
    BoxFactory sticks(100, BoxMix{100, 0, 0});
    BoxFactory fragileOnly(0, BoxMix{0, 100, 0});
    bool allI = true;
    bool allFragile = true;
    for (int i = 0; i < 100; ++i)
    {
        allI = allI && sticks.create()->shape() == ShapeType::I;
        const auto b = fragileOnly.create();
        allFragile = allFragile && b->kindName() == "파손주의" && b->shape() != ShapeType::I;
    }
    check(allI, "막대 확률 100% → 항상 막대");
    check(allFragile, "막대 0%, 비율 0:100:0 → 막대 없이 모두 파손주의");

    bool threw = false;
    try { BoxFactory bad(10, BoxMix{0, 0, 0}); } catch (const invalid_argument&) { threw = true; }
    check(threw, "비율 합 0 → 예외");
}

static void testText()
{
    cout << "[TextUtil / TextEffect]\n";
    check(TextUtil::formatNumber(1234567) == "1,234,567" && TextUtil::formatNumber(-1500) == "-1,500", "천 단위 쉼표");
    check(TextUtil::displayWidth("가a■") == 5, "한글·■는 2열, ASCII는 1열");
    check(TextUtil::padLeft("12", 5) == "   12", "오른쪽 정렬");
    check(TextUtil::formatClock(134000) == "02:14" && TextUtil::formatClock(400) == "00:01", "남은 시간 mm:ss, 1초 미만은 올림");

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

    TimeLimitCondition timed(make_unique<LineCountCondition>(10), 180000);
    check(timed.isCleared(progressOf(10, 179000)), "제한 시간 안에 10단 → 클리어");
    check(timed.isFailed(progressOf(9, 180000)) && timed.failReason(progressOf(9, 180000)) == "시간 초과", "180초에 9단 → 시간 초과");
    check(!timed.isCleared(progressOf(10, 180000)) && timed.isFailed(progressOf(10, 180000)),
          "시간이 끝난 순간 10단 → 클리어 아니면 실패 (판이 안 끝나던 버그)");
    check(timed.timeLeftMs(progressOf(0, 46000)) == 134000, "남은 시간 = 제한 - 경과");
    check(timed.clearBonus(progressOf(10, 46500)) == 133 * 10, "남은 초(버림) × 10점 보너스");

    const vector<Stage> stages = createStoryStages();
    check(stages.size() == 4 && stages[0].title() == "1일차 · 첫 출근", "스토리 4일");
    check(stages[2].createGimmicks().size() == 2, "3일차 기믹 2개 (견본을 복제)");
    check(stages[3].clearCondition().hasTimeLimit(), "4일차는 제한 시간");
}

// 기믹 테스트용 가짜 창구: 화면·소리 대신 기록만 남긴다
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
    check(boss.isPatrolling() && boss.scoreMultiplier() == 2, "40초: 순찰 시작, 배율 2");
    advance(boss, host2, 15000);
    check(!boss.isPatrolling() && boss.scoreMultiplier() == 1, "15초 뒤 순찰 끝");

    auto copy = rush.clone();
    check(copy->hudLine().text.find("1단계") != string::npos, "clone()은 처음 상태(1단계)로 새로 만든다");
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

static void testScoreAndLog()
{
    cout << "[ScoreKeeper / WorkLog]\n";
    ScoreKeeper score;
    check(score.scoreLines({makeRow(0, 0)}, 1).base == 100, "1단 = 100점");
    const LineClearScore bonus = score.scoreLines({makeRow(3, 4), makeRow(0, 3)}, 2);
    check(bonus.base == 600 && bonus.safeBonus == 30 && bonus.frozenBonus == 150, "순찰 중 2단: 배율은 단 수 점수에만, 보너스는 그대로");
    ScoreKeeper low;
    check(low.applyBreak(2) == 0 && low.score() == 0 && low.breaks() == 1, "점수는 0 아래로 안 내려가고 파손 횟수는 센다");

    WorkLog log(4);
    check(log.isUnlocked(1) && !log.isUnlocked(2), "처음엔 1일차만 열림");
    log.record(1, DayResult{false, 2, 300, 1});
    log.record(1, DayResult{true, 5, 200, 0});
    check(log.day(1).cleared && log.day(1).score == 200 && log.isUnlocked(2), "클리어한 판이 실패한 판보다 우선, 다음 날 열림");
    check(WorkLog::wage(log.day(1), 80000) == 82000, "클리어 일당 = 기본 + 점수 × 10");
    check(log.ending() == Ending::C, "4일 다 못 끝내면 엔딩 C");
    for (int day = 2; day <= 4; ++day)
    {
        log.record(day, DayResult{true, 10, 3000, 1});
    }
    check(log.ending() == Ending::A, "모두 클리어 + 총점 8,000 이상 + 파손 5회 이하 → 엔딩 A");

    TutorialGuide guide(true, 5);
    check(guide.currentTip().find("옮겨") != string::npos, "첫 팁은 좌우 이동");
    NoticeBoard board;
    board.post("a", Color::Red);
    board.post("b", Color::Red);
    board.post("c", Color::Red);
    check(board.notices().size() == 2 && board.notices().front().text == "b", "알림은 최근 2개만");
    board.update(2000);
    check(board.notices().empty(), "2초 뒤 사라진다");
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
    check(Script::forDay(1, StoryMoment::Start).size() == 7, "1일차 시작 대사 7줄");
}

int main()
{
    testBoard();
    testBoxes();
    testText();
    testConditions();
    testGimmicks();
    testScoreAndLog();
    testScript();

    cout << "\npassed " << g_passed << ", failed " << g_failed << '\n';
    return g_failed == 0 ? 0 : 1;
}
