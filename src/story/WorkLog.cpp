#include "WorkLog.h"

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

void WorkLog::record(int day, const DayResult& result)
{
    DayRecord& rec = at(day);
    ++rec.attempts;

    // 이번 판이 더 좋은 기록이면 바꾼다: 클리어가 실패보다 낫고, 같으면 점수가 높은 쪽
    const bool better = !rec.played
        || (result.cleared && !rec.cleared)
        || (result.cleared == rec.cleared && result.score > rec.score);
    if (!better)
    {
        return;
    }
    rec.played = true;
    rec.cleared = rec.cleared || result.cleared;
    rec.lines = result.lines;
    rec.score = result.score;
    rec.breaks = result.breaks;
}

void WorkLog::countRestart(int day)
{
    ++at(day).attempts;
}

bool WorkLog::allCleared() const
{
    for (const DayRecord& rec : m_days)
    {
        if (!rec.cleared)
        {
            return false;
        }
    }
    return true;
}

int WorkLog::totalScore() const
{
    int sum = 0;
    for (const DayRecord& rec : m_days)
    {
        sum += rec.played ? rec.score : 0;
    }
    return sum;
}

int WorkLog::totalBreaks() const
{
    int sum = 0;
    for (const DayRecord& rec : m_days)
    {
        sum += rec.played ? rec.breaks : 0;
    }
    return sum;
}

int WorkLog::totalLines() const
{
    int sum = 0;
    for (const DayRecord& rec : m_days)
    {
        sum += rec.played ? rec.lines : 0;
    }
    return sum;
}

int WorkLog::totalRetries() const
{
    int sum = 0;
    for (const DayRecord& rec : m_days)
    {
        sum += rec.retries();
    }
    return sum;
}

long long WorkLog::wage(const DayRecord& record, int baseWage)
{
    if (!record.played)
    {
        return 0;
    }
    const long long base = record.cleared ? baseWage : baseWage / 2;
    return base + static_cast<long long>(record.score) * kWagePerPoint;
}

Ending WorkLog::ending() const
{
    if (!allCleared())
    {
        return Ending::C;
    }
    if (totalScore() >= kEndingAScore && totalBreaks() <= kEndingAMaxBreaks)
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
