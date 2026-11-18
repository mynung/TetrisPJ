#pragma once
#include <memory>

#include "ClearCondition.h"

// "제한 시간 안에 (다른 조건)을 달성" 조건 (4일차: 180초 안에 10단).
//
// 다른 조건 하나를 안에 품고, 시간 제한만 덧씌운다 (데코레이터 패턴).
// 그래서 "제한 시간 + 줄 수"뿐 아니라 나중에 "제한 시간 + 특정 박스 빼내기"도
// 새 클래스 없이 조합만으로 만들 수 있다.
class TimeLimitCondition : public ClearCondition
{
public:
    static constexpr int kBonusPerSecond = 10;   // 클리어 시 남은 시간 1초당 점수

    // inner가 nullptr이거나 limit이 0 이하면 std::invalid_argument
    TimeLimitCondition(std::unique_ptr<ClearCondition> inner, std::chrono::milliseconds limit);

    bool isCleared(const StageProgress& progress) const override;    // 시간 안에 inner 달성
    bool isFailed(const StageProgress& progress) const override;     // 시간이 다 됐는데 inner 미달, 또는 inner 자체 실패
    std::string_view failReason(const StageProgress& progress) const override;
    int targetLines() const override;
    int remainingLines(const StageProgress& progress) const override;
    std::optional<std::chrono::milliseconds> timeLeft(const StageProgress& progress) const override;
    int clearBonus(const StageProgress& progress) const override;   // inner 보너스 + 남은 초 × 10

private:
    std::unique_ptr<ClearCondition> m_inner;
    std::chrono::milliseconds m_limit;
};
