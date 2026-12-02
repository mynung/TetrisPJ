#pragma once
#include <vector>

// 엔딩 종류 (위에서부터 먼저 맞는 것 하나)
enum class Ending
{
    A,   // 4일 모두 클리어 + 총 수당 100,000원 이상 + 총 파손 6회 이하
    B,   // 4일 모두 클리어
    C    // 다 끝내지 못하고 퇴근
};

// 한 판의 결과
struct DayResult
{
    bool cleared = false;
    int lines = 0;
    int pay = 0;      // 번 수당(원), 기본급 제외
    int breaks = 0;
};

// 근무일 하나의 기록 (가장 좋은 판을 남긴다)
struct DayRecord
{
    int attempts = 0;      // 시작한 판 수
    bool played = false;   // 끝까지 간 판이 있나
    bool cleared = false;
    int lines = 0;
    int pay = 0;
    int breaks = 0;

    int retries() const { return attempts > 1 ? attempts - 1 : 0; }
};

// 4일 동안의 근무 기록: 열린 날, 날마다의 최고 기록, 일당, 엔딩 판정
class WorkLog
{
public:
    static constexpr int kEndingAPay = 100000;      // 엔딩 A 총 수당 기준(원)
    static constexpr int kEndingAMaxBreaks = 6;     // 엔딩 A 총 파손 한도

    explicit WorkLog(int dayCount);

    int dayCount() const { return static_cast<int>(m_days.size()); }

    const DayRecord& day(int day) const;

    // 1일차는 처음부터 열려 있고, 그 뒤는 전날을 클리어해야 열린다
    bool isUnlocked(int day) const;

    // 끝까지 간 판을 기록한다. 기록이 바뀌었으면 true
    bool record(int day, const DayResult& result);

    // "처음부터": 판 수만 늘린다 (재작업 1회)
    void countRestart(int day);

    bool allCleared() const;
    int playedDays() const;     // 정산서에 나오는 날 수
    int totalPay() const;
    int totalBreaks() const;
    int totalLines() const;
    int totalRetries() const;

    // 그날 일당: 클리어면 기본급 + 수당, 실패만 했으면 기본급 절반 + 수당
    static long long wage(const DayRecord& record, int baseWage);

    Ending ending() const;

    // 새 게임: 모든 기록을 지운다
    void reset();

private:
    DayRecord& at(int day);

    std::vector<DayRecord> m_days;
};
