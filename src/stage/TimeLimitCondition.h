#pragma once
#include <memory>

#include "ClearCondition.h"

// "제한 시간 안에 (다른 조건)을 달성" 조건 (4일차: 3분 안에 10단).
//
// 다른 조건 하나를 안에 품고(포함, has-a), 시간 제한만 덧씌운다.
// 그래서 "제한 시간 + 줄 수"뿐 아니라 나중에 "제한 시간 + 특정 박스 빼내기"도
// 새 클래스 없이 조합만으로 만들 수 있다.
class TimeLimitCondition : public ClearCondition
{
public:
    // inner가 nullptr이거나 limitMs가 0 이하면 std::invalid_argument
    TimeLimitCondition(std::unique_ptr<ClearCondition> inner, int limitMs);

    bool isCleared(const StageProgress& progress) const override;    // 시간 안에 inner 달성
    bool isFailed(const StageProgress& progress) const override;     // 시간이 다 됨 (isCleared의 반대), 또는 inner 실패
    std::string failReason(const StageProgress& progress) const override;
    std::string describe() const override;                           // "3분 안에 10단 적재"
    std::string bonusRule() const override;                          // "남은 시간 1초당 200원"
    int targetLines() const override;
    int remainingLines(const StageProgress& progress) const override;
    bool hasTimeLimit() const override;
    int timeLeftMs(const StageProgress& progress) const override;
    int clearBonus(const StageProgress& progress) const override;   // inner 수당 + 남은 초 × 200원

private:
    std::unique_ptr<ClearCondition> m_inner;
    int m_limitMs;
};
