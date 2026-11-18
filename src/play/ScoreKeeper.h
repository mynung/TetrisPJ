#pragma once
#include <array>
#include <vector>

#include "../board/Board.h"

// 줄을 지웠을 때 점수가 어떻게 나왔는지 (알림·소리를 고르려고 항목별로 나눠 돌려준다)
struct LineClearScore
{
    int lines = 0;            // 동시에 지운 단 수
    int base = 0;             // 단 수 점수 (반장 순찰 배율 적용)
    int safeCells = 0;        // 안전 적재 칸 수 (파손 안 된 ▣)
    int safeBonus = 0;
    int frozenBundles = 0;    // 냉동 묶음 줄 수 (▤ 4칸 이상인 줄)
    int frozenBonus = 0;

    int total() const { return base + safeBonus + frozenBonus; }
};

// 점수 계산 규칙 (기획안 "점수표"). 점수와 파손 횟수를 들고 있다.
// PlayScene에서 떼어 낸 이유: 점수 규칙은 화면·입력 없이 테스트할 수 있어야 하고,
// 밸런싱 때 이 파일만 보면 되게 하기 위해서다.
class ScoreKeeper
{
public:
    static constexpr std::array<int, 5> kLineScores{0, 100, 300, 500, 800};   // 동시에 0~4단
    static constexpr int kSafeLoadPerCell = 10;
    static constexpr int kFrozenBundleBonus = 150;
    static constexpr int kFrozenBundleMinCells = 4;
    static constexpr int kBreakPenalty = 50;

    // 지운 줄들로 점수를 계산해 더한다. multiplier는 단 수 점수에만 곱한다 (보너스는 그대로)
    LineClearScore scoreLines(const std::vector<Board::Row>& rows, int multiplier);

    // 파손 감점(× multiplier)을 적용하고 실제로 깎인 점수를 돌려준다. 점수는 0 아래로 내려가지 않는다
    int applyBreak(int multiplier);

    // 클리어 보너스 등 그냥 더하는 점수
    void addBonus(int points);

    int score() const { return m_score; }
    int breaks() const { return m_breaks; }

private:
    int m_score = 0;
    int m_breaks = 0;
};
