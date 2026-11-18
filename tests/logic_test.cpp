// 화면·키보드 없이 게임 규칙만 검사하는 테스트.
// src 밖에 두는 이유: main()이 하나 더 있어서 게임 빌드(src 전체)에 섞이면 안 되기 때문이다.
//
// macOS·Linux:
//   clang++ -std=c++17 -I src tests/logic_test.cpp src/board/*.cpp src/box/*.cpp src/stage/*.cpp src/gimmick/*.cpp \
//       src/play/*.cpp src/story/*.cpp src/sound/*.cpp src/render/TextUtil.cpp src/render/ScreenBuffer.cpp \
//       -o build/logic_test && ./build/logic_test
#include <functional>
#include <iostream>
#include <random>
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

using namespace std::chrono_literals;

namespace
{
    int g_failed = 0;
    int g_passed = 0;

    void check(bool condition, const std::string& what)
    {
        if (condition)
        {
            ++g_passed;
        }
        else
        {
            ++g_failed;
            std::cout << "  FAIL: " << what << '\n';
        }
    }

    bool throws(const std::function<void()>& f)
    {
        try
        {
            f();
        }
        catch (const std::exception&)
        {
            return true;
        }
        return false;
    }

    void fillRow(Board& board, int y, int exceptX = -1)
    {
        for (int x = 0; x < Board::kWidth; ++x)
        {
            if (x != exceptX)
            {
                board.lock({Point{x, y}}, Cell{CellKind::Normal, Color::Gray});
            }
        }
    }

    void testBoard()
    {
        std::cout << "[Board]\n";
        Board board;
        check(board.isFree({0, 0}) && board.isFree({11, 19}), "빈 게임판은 모든 칸이 비어 있다");
        check(board.isFree({5, -3}), "게임판 위쪽 밖은 지나갈 수 있는 빈 공간");
        check(!board.isFree({-1, 5}) && !board.isFree({12, 5}) && !board.isFree({3, 20}), "좌우 벽·바닥은 막혀 있다");
        check(throws([&] { board.at({0, -1}); }), "at()은 게임판 밖에서 예외");

        check(!board.lock({Point{4, -1}, Point{4, 0}}, Cell{CellKind::Normal, Color::Red}), "위쪽 밖에 걸린 채 고정 → 적재 실패(false)");
        check(board.isFree({4, 0}), "적재 실패면 아무 칸도 고정하지 않는다");

        // 아래에서 1번째(19)와 3번째(17) 줄만 꽉 채우고, 18번째 줄은 한 칸 비운다
        fillRow(board, 19);
        fillRow(board, 18, 5);
        fillRow(board, 17);
        const std::vector<int> full = board.findFullRows();
        check(full == std::vector<int>({17, 19}), "떨어져 있는 꽉 찬 줄 두 개를 찾는다");

        const auto removed = board.clearRows(full);
        check(removed.size() == 2, "지운 줄 내용 두 개를 돌려준다");
        check(board.at({5, 19}).isEmpty() && !board.at({0, 19}).isEmpty(), "비어 있던 18번 줄이 맨 아래로 내려온다");
        check(board.at({0, 18}).isEmpty() && board.at({0, 17}).isEmpty(), "그 위는 빈 줄");
        check(board.findFullRows().empty(), "지운 뒤에는 꽉 찬 줄이 없다");
        check(board.topFilledRow() == 19, "가장 높이 쌓인 줄 = 19");

        check(throws([&] { board.lock({Point{0, 19}}, Cell{CellKind::Normal, Color::Red}); }), "이미 찬 칸에 고정하면 예외");
    }

    void testShapes()
    {
        std::cout << "[Shape / Box]\n";
        for (int s = 0; s < kShapeCount; ++s)
        {
            for (int r = 0; r < kRotationCount; ++r)
            {
                check(shape::cells(shape::fromIndex(s), r).size() == 4, "모든 모양·회전은 4칸");
            }
        }
        int rotation = 0;
        for (int i = 0; i < kRotationCount; ++i)
        {
            rotation = shape::nextRotation(rotation);
        }
        check(rotation == 0, "네 번 돌리면 제자리");

        // T('ㅓ', 회전 0)을 시계 방향으로 돌리면 'ㅗ'(회전 3)
        check(shape::nextRotation(0) == 3, "↑ = 시계 방향: ㅓ → ㅗ");

        NormalBox box(ShapeType::O);
        const auto cells = box.cellsAt({4, -3});
        check(cells.size() == 4 && cells.front() == Point{4, -3}, "cellsAt은 origin만큼 옮긴 좌표");
        check(box.cell().kind == CellKind::Normal && box.cell().color == Color::Blue, "일반 O 박스는 파랑 ■");
        check(box.onHardDrop(10) == LandingEvent::None, "일반 박스는 하드드롭해도 아무 일 없음");

        FragileBox fragile(ShapeType::I);
        check(fragile.onHardDrop(1) == LandingEvent::None && !fragile.isBroken(), "파손주의: 1칸 하드드롭은 괜찮다");
        check(fragile.onHardDrop(2) == LandingEvent::Broken && fragile.isBroken(), "파손주의: 2칸 이상이면 깨진다");
        check(fragile.cell().kind == CellKind::Broken, "깨진 뒤에는 ▒로 고정된다");
        check(fragile.onHardDrop(5) == LandingEvent::None, "이미 깨진 박스는 다시 깨지지 않는다");
    }

    void testFactory()
    {
        std::cout << "[BoxFactory]\n";
        std::mt19937 rng(42);
        BoxFactory sticks(100, BoxMix{100, 0, 0});
        bool allI = true;
        for (int i = 0; i < 50; ++i)
        {
            allI = allI && sticks.create(rng)->shape() == ShapeType::I;
        }
        check(allI, "막대 확률 100% → 항상 막대");

        BoxFactory noSticks(0, BoxMix{0, 100, 0});
        bool noI = true;
        bool allFragile = true;
        for (int i = 0; i < 200; ++i)
        {
            const auto box = noSticks.create(rng);
            noI = noI && box->shape() != ShapeType::I;
            allFragile = allFragile && box->kindName() == "파손주의";
        }
        check(noI, "막대 확률 0% → 막대 안 나옴");
        check(allFragile, "비율 0:100:0 → 모두 파손주의");

        check(throws([] { BoxFactory(101, BoxMix{}); }), "막대 확률 101 → 예외");
        check(throws([] { BoxFactory(10, BoxMix{0, 0, 0}); }), "비율 합 0 → 예외");
        check(throws([] { BoxFactory(10, BoxMix{-1, 50, 50}); }), "음수 비율 → 예외");
    }

    void testText()
    {
        std::cout << "[TextUtil]\n";
        check(text::formatNumber(1234567) == "1,234,567", "천 단위 쉼표");
        check(text::formatNumber(0) == "0" && text::formatNumber(-1500) == "-1,500", "0과 음수");
        check(text::displayWidth("가a■") == 5, "한글·■는 2열, ASCII는 1열");
        check(text::padLeft("12", 5) == "   12", "오른쪽 정렬");
        check(text::formatClock(std::chrono::milliseconds{134000}) == "02:14", "남은 시간 mm:ss");
        check(text::formatClock(std::chrono::milliseconds{400}) == "00:01", "1초 미만은 올림");
        check(text::formatClock(std::chrono::milliseconds{0}) == "00:00", "0초");
    }

    void testConditions()
    {
        std::cout << "[ClearCondition]\n";
        LineCountCondition five(5);
        check(!five.isCleared({4, 0ms}) && five.isCleared({5, 0ms}), "5단 목표: 4단 미달, 5단 클리어");
        check(five.isCleared({7, 0ms}), "한꺼번에 지워 목표를 넘어도 클리어 (원본 == 버그 수정)");
        check(five.remainingLines({7, 0ms}) == 0, "남은 단은 0 아래로 내려가지 않는다");
        check(!five.timeLeft({0, 0ms}).has_value(), "줄 수 조건에는 제한 시간이 없다");
        check(throws([] { LineCountCondition(0); }), "목표 0단 → 예외");

        TimeLimitCondition timed(std::make_unique<LineCountCondition>(10), 180s);
        check(timed.isCleared({10, 179s}) && !timed.isFailed({10, 179s}), "제한 시간 안에 10단 → 클리어");
        check(!timed.isCleared({9, 179s}) && !timed.isFailed({9, 179s}), "아직 시간 남음 → 진행 중");
        check(timed.isFailed({9, 180s}) && timed.failReason({9, 180s}) == "시간 초과", "180초에 9단 → 시간 초과");
        check(timed.timeLeft({0, 46s}).value() == 134s, "남은 시간 = 제한 - 경과");
        check(timed.clearBonus({10, 46500ms}) == 133 * 10, "남은 초(버림) × 10점 보너스");
        check(timed.targetLines() == 10, "목표 단 수는 안쪽 조건 것");
        check(throws([] { TimeLimitCondition(nullptr, 10s); }), "안쪽 조건 없음 → 예외");
    }

    void testStages()
    {
        std::cout << "[Stage]\n";
        const std::vector<Stage> stages = createStoryStages();
        check(stages.size() == 4, "스토리 4일");
        check(stages.at(0).title() == "1일차 · 첫 출근" && stages.at(0).hasTutorial(), "1일차는 튜토리얼");
        check(stages.at(2).createGimmicks().size() == 2, "3일차 기믹 2개 (컨베이어 + 반장)");
        check(stages.at(3).clearCondition().timeLeft({0, 0ms}).has_value(), "4일차는 제한 시간");
        check(stages.at(3).baseWage() == 130000, "4일차 기본 일당 130,000원");
        check(throws([] { Stage(StageInfo{1, "x", 0ms, 10, BoxMix{}, 0, false}, std::make_unique<LineCountCondition>(1), {}); }),
              "낙하 간격 0 → 예외");
        check(throws([] { Stage(StageInfo{1, "x", 500ms, 10, BoxMix{}, 0, false}, nullptr, {}); }), "조건 없음 → 예외");
    }

    // 기믹 테스트용 가짜 창구: 화면·소리 대신 기록만 남긴다
    class FakeHost : public GimmickHost
    {
    public:
        void notify(const std::string& text, Color) override { notices.push_back(text); }
        void playSound(Sfx) override {}
        std::chrono::milliseconds dropInterval() const override { return interval; }
        void setDropInterval(std::chrono::milliseconds value) override { interval = value; }
        std::mt19937& random() override { return rng; }

        std::vector<std::string> notices;
        std::chrono::milliseconds interval{500};
        std::mt19937 rng{7};
    };

    void advance(Gimmick& gimmick, FakeHost& host, std::chrono::milliseconds total)
    {
        for (auto t = 0ms; t < total; t += 15ms)
        {
            gimmick.update(15ms, host);
        }
    }

    void testGimmicks()
    {
        std::cout << "[Gimmick]\n";
        FakeHost host;
        ConveyorRushGimmick rush(30s);
        advance(rush, host, 29s);
        check(host.interval == 500ms && rush.level() == 1, "30초 전에는 그대로");
        advance(rush, host, 1s + 15ms);
        check(host.interval == 450ms && rush.level() == 2, "30초마다 ×0.9 (500 → 450)");
        host.interval = 260ms;
        advance(rush, host, 30s);
        check(host.interval == 250ms, "최소 250ms 아래로는 안 내려간다");
        advance(rush, host, 30s);
        check(host.interval == 250ms, "이미 최소면 더 줄지 않는다");

        FakeHost host2;
        SupervisorGimmick boss;
        advance(boss, host2, 36s);
        check(!boss.isPatrolling() && host2.notices.empty(), "36초: 아직 안 옴");
        advance(boss, host2, 2s);
        check(!host2.notices.empty() && host2.notices.back() == "반장님 오신다!", "37초: 3초 전 예고");
        advance(boss, host2, 3s);
        check(boss.isPatrolling() && boss.scoreMultiplier() == 2, "40초: 순찰 시작, 배율 2");
        boss.onLinesCleared(2, host2);
        check(host2.notices.back().rfind("[박 반장]", 0) == 0, "순찰 중 2단 동시 출고 → 반장의 한마디");
        advance(boss, host2, 15s);
        check(!boss.isPatrolling() && boss.scoreMultiplier() == 1, "15초 뒤 순찰 끝, 배율 1");
    }
}

namespace
{
    Board::Row makeRow(int fragile, int frozen)
    {
        Board::Row row{};
        int x = 0;
        for (int i = 0; i < fragile; ++i)
        {
            row[static_cast<std::size_t>(x++)] = Cell{CellKind::Fragile, Color::DarkRed};
        }
        for (int i = 0; i < frozen; ++i)
        {
            row[static_cast<std::size_t>(x++)] = Cell{CellKind::Frozen, Color::DarkSkyBlue};
        }
        while (x < Board::kWidth)
        {
            row[static_cast<std::size_t>(x++)] = Cell{CellKind::Normal, Color::Red};
        }
        return row;
    }

    void testScore()
    {
        std::cout << "[ScoreKeeper]\n";
        ScoreKeeper score;
        LineClearScore one = score.scoreLines({makeRow(0, 0)}, 1);
        check(one.base == 100 && score.score() == 100, "1단 = 100점");
        LineClearScore four = score.scoreLines({makeRow(0, 0), makeRow(0, 0), makeRow(0, 0), makeRow(0, 0)}, 2);
        check(four.base == 1600, "반장 순찰 중 4단 = 800 × 2");
        LineClearScore bonus = score.scoreLines({makeRow(3, 4), makeRow(0, 3)}, 2);
        check(bonus.base == 600 && bonus.safeBonus == 30 && bonus.frozenBundles == 1 && bonus.frozenBonus == 150,
              "보너스는 배율 없이: 안전 적재 3칸 +30, 냉동 묶음은 ▤ 4칸 이상인 줄만 +150");
        check(score.score() == 100 + 1600 + 780, "점수 누적");

        ScoreKeeper low;
        low.scoreLines({makeRow(0, 0)}, 1);
        check(low.applyBreak(2) == 100 && low.score() == 0 && low.breaks() == 1, "파손 감점 ×2, 점수는 0 아래로 안 내려감");
        check(low.applyBreak(1) == 0 && low.breaks() == 2, "0점이어도 파손 횟수는 센다");
    }

    void testWorkLog()
    {
        std::cout << "[WorkLog]\n";
        WorkLog log(4);
        check(log.isUnlocked(1) && !log.isUnlocked(2), "처음엔 1일차만 열림");
        log.record(1, DayResult{false, 2, 300, 1});
        check(log.day(1).played && !log.day(1).cleared && !log.isUnlocked(2), "실패만 하면 다음 날 안 열림");
        log.record(1, DayResult{true, 5, 200, 0});
        check(log.day(1).cleared && log.day(1).score == 200 && log.isUnlocked(2), "클리어한 판이 실패한 판보다 우선");
        log.record(1, DayResult{false, 9, 900, 0});
        check(log.day(1).score == 200, "클리어한 뒤 실패한 판은 기록을 덮지 않는다");
        log.countRestart(1);
        check(log.day(1).retries() == 3, "재작업 = 시작한 판 수 - 1");

        check(WorkLog::wage(log.day(1), 80000) == 80000 + 2000, "클리어 일당 = 기본 + 점수 × 10");
        check(WorkLog::wage(DayRecord{1, true, false, 0, 100, 0}, 80000) == 40000 + 1000, "실패만 한 날 = 기본의 절반 + 점수 × 10");
        check(WorkLog::wage(DayRecord{}, 80000) == 0, "안 한 날 = 0원");
        check(log.ending() == Ending::C, "4일 다 못 끝내면 엔딩 C");

        for (int day = 2; day <= 4; ++day)
        {
            log.record(day, DayResult{true, 10, 2000, 1});
        }
        check(log.allCleared() && log.totalScore() == 6200 && log.ending() == Ending::B, "모두 클리어 + 총점 부족 → 엔딩 B");
        log.record(2, DayResult{true, 12, 4000, 0});
        check(log.totalScore() == 8200 && log.totalBreaks() == 2 && log.ending() == Ending::A, "총점 8,000 이상 + 파손 5회 이하 → 엔딩 A");
        log.reset();
        check(!log.day(1).played && !log.isUnlocked(2), "reset하면 처음부터");
    }

    void testTutorialAndNotices()
    {
        std::cout << "[Tutorial / Notice]\n";
        TutorialGuide off(false, 5);
        check(!off.currentTip().has_value(), "튜토리얼이 없는 날은 팁 없음");

        TutorialGuide guide(true, 5);
        check(guide.currentTip().value().find("옮겨") != std::string::npos, "첫 팁은 좌우 이동");
        guide.onAction(TutorialAction::HardDrop);
        check(guide.currentTip().value().find("옮겨") != std::string::npos, "순서에 안 맞는 행동은 넘어가지 않음");
        for (TutorialAction a : {TutorialAction::Move, TutorialAction::Rotate, TutorialAction::SoftDrop,
                                 TutorialAction::HardDrop, TutorialAction::LineClear})
        {
            guide.onAction(a);
        }
        check(guide.currentTip().value().find("5단") != std::string::npos, "마지막 팁은 목표 단 수");
        guide.update(5s);
        check(!guide.currentTip().has_value(), "마지막 팁은 5초 뒤 사라짐");

        NoticeBoard board;
        board.post("a", Color::Red);
        board.post("b", Color::Red);
        board.post("c", Color::Red);
        check(board.notices().size() == 2 && board.notices().front().text == "b", "최근 2개만 남는다");
        board.update(2s);
        check(board.notices().empty(), "2초 뒤 사라진다");
    }

    void testStory()
    {
        std::cout << "[Script / TextEffect]\n";
        check(!throws([] { script::validate(4); }), "4일치 시작·클리어·실패 대사와 엔딩 3종이 모두 있다");
        check(throws([] { script::validate(5); }), "대사가 없는 날이 있으면 시작할 때 예외");
        check(script::forDay(1, StoryMoment::Start).size() == 7, "1일차 시작 대사 7줄");
        check(script::forEnding(Ending::A).back().speaker == Speaker::Me, "엔딩 A 마지막 줄은 주인공");

        TextEffect typer(std::chrono::milliseconds{30});
        typer.start("가나a");
        typer.update(std::chrono::milliseconds{30});
        check(typer.visibleText() == "가", "30ms에 한 글자 (한글을 반으로 자르지 않음)");
        typer.update(std::chrono::milliseconds{60});
        check(typer.visibleText() == "가나a" && typer.isFinished(), "다 나오면 끝");
        typer.start("다라");
        typer.finish();
        check(typer.visibleText() == "다라", "finish()는 한 번에 전부");
    }
}

int main()
{
    testStory();
    testScore();
    testWorkLog();
    testTutorialAndNotices();
    testBoard();
    testShapes();
    testFactory();
    testText();
    testConditions();
    testStages();
    testGimmicks();

    std::cout << "\npassed " << g_passed << ", failed " << g_failed << '\n';
    return g_failed == 0 ? 0 : 1;
}
