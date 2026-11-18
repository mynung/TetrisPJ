#pragma once
#include <chrono>
#include <optional>
#include <string_view>

// 스테이지 진행 상황 스냅숏. PlayScene이 채워서 ClearCondition에 넘긴다.
// 조건마다 필요한 정보가 다르므로(줄 수, 경과 시간 ...) 하나의 구조체로 묶어서 넘긴다.
// 새 조건에 정보가 더 필요하면(예: 하차 스테이지의 "빼낸 목표 박스 수") 필드만 추가하면 되고,
// 기존 조건 클래스와 가상 함수 시그니처는 바뀌지 않는다.
struct StageProgress
{
    int clearedLines = 0;                    // 이 판에서 출고한 단 수
    std::chrono::milliseconds elapsed{0};    // 이 판이 시작된 뒤 실제로 플레이한 시간 (일시정지·연출 제외)
};

// 스테이지 목표의 공통 인터페이스.
// 원본은 "clear_line == lines" 한 가지 조건만 main()에 박혀 있었다.
// 목표를 클래스로 분리하면 줄 수 / 제한 시간 / 특정 박스 제거 같은 스테이지를
// PlayScene 수정 없이 조건 클래스만 추가해서 만들 수 있다. (다형성)
class ClearCondition
{
public:
    // Stage가 unique_ptr<ClearCondition>으로 자식 객체를 지우므로 가상 소멸자가 필요하다.
    virtual ~ClearCondition() = default;

    // 목표 달성 여부. true면 그날 근무 완료.
    virtual bool isCleared(const StageProgress& progress) const = 0;

    // 조건 때문에 실패했는가 (예: 제한 시간 초과). 대부분의 조건은 실패가 없으므로 기본은 false.
    // 박스가 꼭대기까지 차는 적재 실패는 조건과 상관없이 PlayScene이 따로 판정한다.
    virtual bool isFailed(const StageProgress& /*progress*/) const { return false; }

    // isFailed가 true일 때 결과 창에 띄울 말
    virtual std::string_view failReason(const StageProgress& /*progress*/) const { return "목표 미달"; }

    // HUD "남은 단 7 / 15"에 쓸 목표 단 수와 남은 단 수
    virtual int targetLines() const = 0;
    virtual int remainingLines(const StageProgress& progress) const = 0;

    // 남은 제한 시간. 시간 제한이 없는 조건은 nullopt (HUD에 시간 줄을 그리지 않는다)
    virtual std::optional<std::chrono::milliseconds> timeLeft(const StageProgress& /*progress*/) const
    {
        return std::nullopt;
    }

    // 클리어한 순간 더해 줄 보너스 점수 (예: 남은 시간 1초당 +10). 기본은 0
    virtual int clearBonus(const StageProgress& /*progress*/) const { return 0; }
};
