#pragma once
#include <memory>

#include "ClearCondition.h"

// "파손이 한도를 넘으면 실패(클레임)" 조건 (3일차: 15단 + 파손 5회까지).
//
// TimeLimitCondition처럼 다른 조건 하나를 안에 품고(포함, has-a) 실패 규칙 하나만 덧붙인다.
// 그래서 줄 수 조건(LineCountCondition)은 고치지 않고 스테이지 데이터에서 감싸기만 하면 된다.
// 묻는 함수는 모두 안쪽 조건에 그대로 물어보고(전달), 파손에 관한 것만 직접 답한다.
class BreakLimitCondition : public ClearCondition
{
public:
    // inner가 nullptr이거나 maxBreaks가 음수면 std::invalid_argument
    BreakLimitCondition(std::unique_ptr<ClearCondition> inner, int maxBreaks);

    bool isCleared(const StageProgress& progress) const override;    // 파손 한도 안에서 inner 달성
    bool isFailed(const StageProgress& progress) const override;     // 파손이 한도를 넘음, 또는 inner 실패
    std::string failReason(const StageProgress& progress) const override;   // "파손 클레임"
    std::string describe() const override;                           // "15단 적재 (파손 5회까지)"
    std::string bonusRule() const override;
    int targetLines() const override;
    int remainingLines(const StageProgress& progress) const override;
    bool hasTimeLimit() const override;
    int timeLeftMs(const StageProgress& progress) const override;
    int breakLimit() const override;                                 // maxBreaks
    int clearBonus(const StageProgress& progress) const override;

private:
    std::unique_ptr<ClearCondition> m_inner;
    int m_maxBreaks;
};
