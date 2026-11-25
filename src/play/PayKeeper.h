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

// 오늘 번 수당(원)과 파손 횟수를 기록하는 장부 (기획안 "일당표").
// 일당 = 기본급(스테이지) + 수당. 점수 대신 처음부터 원 단위로 센다 (상하차 컨셉에 맞게).
// PlayScene에서 떼어 낸 이유: 수당 규칙은 화면·입력 없이 테스트할 수 있어야 하고,
// 밸런싱 때 이 파일만 보면 되게 하기 위해서다.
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

    // 파손 감점(× multiplier)을 적용하고 실제로 깎인 금액을 돌려준다. 수당은 0원 아래로 내려가지 않는다
    int applyBreak(int multiplier);

    // 조기 완료 수당 등 그냥 더하는 금액
    void addBonus(int won);

    int pay() const { return m_pay; }
    int breaks() const { return m_breaks; }

private:
    int m_pay = 0;
    int m_breaks = 0;
};
