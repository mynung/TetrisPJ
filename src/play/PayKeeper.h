#pragma once
#include <array>
#include <vector>

#include "../board/Board.h"

// 줄을 지웠을 때 수당이 어떻게 나왔는지 (알림·소리를 고르려고 항목별로 나눠 돌려준다)
struct LineClearPay
{
    int lines = 0;            // 동시에 지운 단 수
    int base = 0;             // 출고 수당 (반장 순찰 배율 적용)
    int safeCells = 0;        // 안전 적재 칸 수 (파손 안 된 ▣)
    int safeBonus = 0;
    int frozenBundles = 0;    // 냉동 묶음 줄 수 (▤ 4칸 이상인 줄)
    int frozenBonus = 0;

    int total() const { return base + safeBonus + frozenBonus; }
};

// 오늘 번 수당(원)과 파손 횟수를 기록하는 장부.
// 일당 = 기본급(스테이지) + 수당. 점수 대신 처음부터 원 단위로 센다 (상하차 컨셉에 맞게).
// PlayScene에서 떼어 낸 이유: 수당 규칙은 화면·입력 없이 시험할 수 있어야 하기 때문이다.
// (조기 완료 단가는 ClearCondition, 기준 시간은 Stage.cpp, 엔딩 기준은 WorkLog.h에 있다)
class PayKeeper
{
public:
    static constexpr std::array<int, 5> kLinePays{0, 1000, 3000, 5000, 8000};   // 동시에 0~4단 출고
    static constexpr int kSafeLoadPerCell = 100;      // 파손 안 된 ▣ 칸당
    static constexpr int kFrozenBundleBonus = 1500;   // ▤ 4칸 이상인 줄당
    static constexpr int kFrozenBundleMinCells = 4;
    static constexpr int kBreakPenalty = 500;         // 파손·해동·중량 충격 한 번

    // 지운 줄들로 수당을 계산해 더한다. multiplier는 출고 수당에만 곱한다 (보너스는 그대로)
    LineClearPay payLines(const std::vector<Board::Row>& rows, int multiplier);

    // 파손 감점(× multiplier)을 장부에 적고 그 금액을 돌려준다 (늘 규칙 금액: 500원, 순찰 중 1,000원).
    // 하루 수당 합계만 0원 아래로 내려가지 않는다 → 깨진 순서와 상관없이 일당이 같다
    int applyBreak(int multiplier);

    // 조기 완료 수당 등 그냥 더하는 금액
    void addBonus(int won);

    int pay() const { return m_pay > 0 ? m_pay : 0; }   // 하루 수당 합계 (0원부터)
    int earned() const { return m_earned; }               // 출고 수당 + 보너스 (감점·조기 완료는 빼고)
    int penalty() const { return m_penalty; }             // 오늘 감점 합계
    int breaks() const { return m_breaks; }

private:
    int m_pay = 0;       // 번 돈 - 감점 + 조기 완료 (도중에는 음수일 수 있다)
    int m_earned = 0;
    int m_penalty = 0;
    int m_breaks = 0;
};
