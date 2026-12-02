#pragma once
#include <string>

// 스테이지 진행 상황 (PlayScene이 채워 넘긴다)
struct StageProgress
{
    int clearedLines = 0;   // 출고한 단 수
    int elapsedMs = 0;      // 플레이한 시간 (일시정지, 연출 제외)
    int breaks = 0;         // 파손 횟수
};

// 스테이지 목표의 공통 인터페이스 (추상 클래스)
class ClearCondition
{
public:
    // 조기 완료 수당 (1초당, 원)
    static constexpr int kTimeBonusPerSecond = 200;

    // 자식 소멸자까지 불리도록
    virtual ~ClearCondition() = default;

    // 목표 달성
    virtual bool isCleared(const StageProgress& progress) const = 0;

    // 조건 때문에 실패했나 (시간 초과, 파손 한도). 적재 실패는 PlayScene이 따로 본다
    virtual bool isFailed(const StageProgress& progress) const;

    // 실패 이유 (결과 창 제목)
    virtual std::string failReason(const StageProgress& progress) const;

    // 목표 설명 ("15단 적재")
    virtual std::string describe() const = 0;

    // 조기 완료 수당 규칙 설명 (없으면 빈 문자열)
    virtual std::string bonusRule() const;

    // 목표 단 수와 남은 단 수
    virtual int targetLines() const = 0;
    virtual int remainingLines(const StageProgress& progress) const = 0;

    // 시간 제한이 있나
    virtual bool hasTimeLimit() const;
    virtual int timeLeftMs(const StageProgress& progress) const;

    // 파손 한도 (없으면 0)
    virtual int breakLimit() const;

    // 지금 클리어하면 받을 조기 완료 수당
    virtual int clearBonus(const StageProgress& progress) const;

protected:
    // ms → "1분 30초"
    static std::string formatDuration(int ms);
};
