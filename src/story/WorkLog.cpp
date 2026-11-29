#include "WorkLog.h"

#include <algorithm>   // all_of, count_if [14주]
#include <numeric>     // accumulate [14주]
#include <stdexcept>

WorkLog::WorkLog(int dayCount)
{
    if (dayCount < 1)
    {
        throw std::invalid_argument("WorkLog: 근무일은 하루 이상");
    }
    m_days.resize(static_cast<std::size_t>(dayCount));
}

const DayRecord& WorkLog::day(int day) const
{
    if (day < 1 || day > dayCount())
    {
        throw std::out_of_range("WorkLog::day: 없는 근무일");
    }
    return m_days[day - 1];
}

DayRecord& WorkLog::at(int day)
{
    // day()와 같은 검사. day()는 const 함수라 바꿀 수 있는 참조를 돌려줄 수 없어서 따로 둔다
    if (day < 1 || day > dayCount())
    {
        throw std::out_of_range("WorkLog::at: 없는 근무일");
    }
    return m_days[day - 1];
}

bool WorkLog::isUnlocked(int day) const
{
    if (day == 1)
    {
        return true;
    }
    if (day < 1 || day > dayCount())
    {
        return false;
    }
    return this->day(day - 1).cleared;
}

bool WorkLog::record(int day, const DayResult& result)
{
    DayRecord& rec = at(day);
    ++rec.attempts;

    // 이번 판이 더 좋은 기록이면 바꾼다: 클리어가 실패보다 낫고, 같으면 수당이 많은 쪽, 수당도 같으면 파손이 적은 쪽
    // (엔딩 A는 수당과 파손을 같이 보므로, 같은 수당이면 파손이 적은 판을 남긴다)
    const bool sameResult = result.cleared == rec.cleared;
    const bool better = !rec.played
        || (result.cleared && !rec.cleared)
        || (sameResult && result.pay > rec.pay)
        || (sameResult && result.pay == rec.pay && result.breaks < rec.breaks);
    if (!better)
    {
        return false;
    }
    rec.played = true;
    rec.cleared = rec.cleared || result.cleared;
    rec.lines = result.lines;
    rec.pay = result.pay;
    rec.breaks = result.breaks;
    return true;
}

void WorkLog::countRestart(int day)
{
    ++at(day).attempts;
}

bool WorkLog::allCleared() const
{
    // [13주] 람다 [](const DayRecord& rec) { ... }: 그 자리에서 만드는 이름 없는 함수. all_of가 날마다 불러 true/false를 받는다
    return std::all_of(m_days.begin(), m_days.end(), [](const DayRecord& rec) { return rec.cleared; });
}

int WorkLog::playedDays() const
{
    return static_cast<int>(std::count_if(m_days.begin(), m_days.end(), [](const DayRecord& rec) { return rec.played; }));
}

int WorkLog::totalPay() const
{
    // [13주] 람다가 "지금까지의 합 + 이 날 값"을 돌려주면, accumulate가 0부터 날마다 차례로 더한다 (아래 합계 셋도 같은 모양)
    return std::accumulate(m_days.begin(), m_days.end(), 0,
                           [](int sum, const DayRecord& rec) { return sum + (rec.played ? rec.pay : 0); });
}

int WorkLog::totalBreaks() const
{
    return std::accumulate(m_days.begin(), m_days.end(), 0,
                           [](int sum, const DayRecord& rec) { return sum + (rec.played ? rec.breaks : 0); });
}

int WorkLog::totalLines() const
{
    return std::accumulate(m_days.begin(), m_days.end(), 0,
                           [](int sum, const DayRecord& rec) { return sum + (rec.played ? rec.lines : 0); });
}

int WorkLog::totalRetries() const
{
    return std::accumulate(m_days.begin(), m_days.end(), 0,
                           [](int sum, const DayRecord& rec) { return sum + (rec.played ? rec.retries() : 0); });
}

long long WorkLog::wage(const DayRecord& record, int baseWage)
{
    if (!record.played)
    {
        return 0;
    }
    const long long base = record.cleared ? baseWage : baseWage / 2;
    return base + record.pay;
}

Ending WorkLog::ending() const
{
    if (!allCleared())
    {
        return Ending::C;
    }
    if (totalPay() >= kEndingAPay && totalBreaks() <= kEndingAMaxBreaks)
    {
        return Ending::A;
    }
    return Ending::B;
}

void WorkLog::reset()
{
    for (DayRecord& rec : m_days)
    {
        rec = DayRecord{};
    }
}
