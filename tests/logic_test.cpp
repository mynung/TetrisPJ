// 화면·키보드 없이 게임 규칙만 검사하는 테스트.
// src 밖에 두는 이유: main()이 하나 더 있어서 게임 빌드(src 전체)에 섞이면 안 되기 때문이다.
//
// macOS·Linux:
//   clang++ -std=c++17 -I src tests/logic_test.cpp src/board/*.cpp src/box/*.cpp src/render/TextUtil.cpp src/render/ScreenBuffer.cpp -o build/logic_test && ./build/logic_test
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
#include "render/TextUtil.h"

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
}

int main()
{
    testBoard();
    testShapes();
    testFactory();
    testText();

    std::cout << "\npassed " << g_passed << ", failed " << g_failed << '\n';
    return g_failed == 0 ? 0 : 1;
}
