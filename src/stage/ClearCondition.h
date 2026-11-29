#pragma once
#include <string>

// 스테이지 진행 상황. PlayScene이 채워서 ClearCondition에 넘긴다.
// 조건마다 필요한 정보가 달라서(단 수, 시간, 파손 횟수) 하나의 구조체로 묶어서 넘긴다.
// 새 조건에 정보가 더 필요하면 멤버만 더하면 되고, 기존 조건 클래스는 바뀌지 않는다 (breaks가 그렇게 들어왔다).
struct StageProgress
{
    int clearedLines = 0;   // 이 판에서 출고한 단 수
    int elapsedMs = 0;      // 이 판에서 실제로 플레이한 시간 (일시정지·연출 제외, ms)
    int breaks = 0;         // 이 판의 파손 횟수 (파손·해동·중량 충격)
};

// 스테이지 목표의 공통 인터페이스 (추상 클래스).
// 원본은 "clear_line == lines" 한 가지 조건만 main()에 박혀 있었다.
// 목표가 클래스라서, 새 목표는 PlayScene을 고치지 않고 조건 클래스를 더해 만든다
// (4일차 제한 시간 TimeLimitCondition, 3일차 파손 한도 BreakLimitCondition이 이렇게 들어왔다).
class ClearCondition
{
public:
    // 빨리 끝냈을 때 1초당 붙는 조기 완료 수당(원). 모든 조건이 같은 값을 쓴다
    static constexpr int kTimeBonusPerSecond = 200;

    // Stage가 unique_ptr<ClearCondition>으로 자식 객체를 지우므로 가상 소멸자가 필요하다.
    virtual ~ClearCondition() = default;

    // 목표 달성 여부. true면 그날 근무 완료.
    virtual bool isCleared(const StageProgress& progress) const = 0;

    // 조건 때문에 실패했는가 (제한 시간 초과, 파손 한도 초과). 실패가 없는 조건이 많아서 기본은 false.
    // 박스가 꼭대기까지 차는 적재 실패는 조건과 상관없이 PlayScene이 따로 판정한다.
    virtual bool isFailed(const StageProgress& progress) const;

    // isFailed가 true일 때 결과 창 제목 ("시간 초과", "파손 클레임")
    virtual std::string failReason(const StageProgress& progress) const;

    // 목표 설명 ("15단 적재", "3분 안에 10단 적재"). 근무일 선택·근무 안내·게임 설명에 쓴다
    virtual std::string describe() const = 0;

    // 조기 완료 수당 규칙 설명 ("1분 30초 안에 끝내면 남은 1초당 200원"). 수당이 없으면 빈 문자열
    virtual std::string bonusRule() const;

    // HUD "남은 단 7 / 15"에 쓸 목표 단 수와 남은 단 수
    virtual int targetLines() const = 0;
    virtual int remainingLines(const StageProgress& progress) const = 0;

    // 시간 제한이 있는 조건인가. 있으면 timeLeftMs로 남은 시간을 물어본다 (HUD에 시간 줄을 그림)
    virtual bool hasTimeLimit() const;
    virtual int timeLeftMs(const StageProgress& progress) const;

    // 파손 한도 (HUD "파손 2 / 5회"). 한도가 없으면 0
    virtual int breakLimit() const;

    // 지금 클리어하면 받을 조기 완료 수당(원). 빨리 끝낼수록 많다. 기본은 0
    virtual int clearBonus(const StageProgress& progress) const;

protected:
    // ms → "1분 30초" / "3분" / "45초"
    static std::string formatDuration(int ms);
};
