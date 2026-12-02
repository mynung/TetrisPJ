#pragma once
#include <array>
#include <vector>

#include "../board/Board.h"

// 줄을 지웠을 때 수당 내역 (알림, 소리 고르기용)
struct LineClearPay
{
    int lines = 0;
    int base = 0;             // 출고 수당 (순찰 배율 적용)
    int safeCells = 0;        // 파손 안 된 ▣ 칸 수
    int safeBonus = 0;
    int frozenBundles = 0;    // ▤ 4칸 이상인 줄 수
    int frozenBonus = 0;

    int total() const { return base + safeBonus + frozenBonus; }
};

// 오늘 번 수당(원)과 파손 횟수를 기록하는 장부
class PayKeeper
{
public:
    static constexpr std::array<int, 5> kLinePays{0, 1000, 3000, 5000, 8000};   // 동시에 0~4단
    static constexpr int kSafeLoadPerCell = 100;      // 파손 안 된 ▣ 칸당
    static constexpr int kFrozenBundleBonus = 1500;   // ▤ 4칸 이상인 줄당
    static constexpr int kFrozenBundleMinCells = 4;
    static constexpr int kBreakPenalty = 500;         // 파손, 해동, 중량 충격 한 번

    // 지운 줄들의 수당을 더한다 (multiplier는 출고 수당에만)
    LineClearPay payLines(const std::vector<Board::Row>& rows, int multiplier);

    // 파손 감점을 적고 금액을 돌려준다 (하루 합계는 0원 아래로 안 내려간다)
    int applyBreak(int multiplier);

    // 그냥 더하는 금액 (조기 완료 수당 등)
    void addBonus(int won);

    int pay() const { return m_pay > 0 ? m_pay : 0; }   // 하루 수당 합계 (0원 이상)
    int earned() const { return m_earned; }               // 출고 수당 + 보너스
    int penalty() const { return m_penalty; }
    int breaks() const { return m_breaks; }

private:
    int m_pay = 0;       // 도중에는 음수일 수 있다
    int m_earned = 0;
    int m_penalty = 0;
    int m_breaks = 0;
};
