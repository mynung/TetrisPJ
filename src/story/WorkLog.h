#pragma once
#include <vector>

// 엔딩 종류 (기획안: 위에서부터 먼저 맞는 것 하나)
enum class Ending
{
    A,   // 그린조아물류의 새 얼굴: 4일 모두 클리어 + 총 수당 100,000원 이상 + 총 파손 6회 이하
    B,   // 무사히 퇴근: 4일 모두 클리어
    C    // 내일 또 오자: 다 끝내지 못하고 퇴근
};

// 한 판이 끝났을 때의 결과 (PlayScene이 만들어 넘긴다)
struct DayResult
{
    bool cleared = false;
    int lines = 0;    // 출고한 단 수
    int pay = 0;      // 번 수당(원). 기본급은 빼고
    int breaks = 0;   // 파손 횟수 (파손·해동·중량 충격)
};

// 근무일 하나의 기록. 여러 번 했으면 가장 좋은 판을 남긴다 (클리어한 판 > 실패한 판, 같으면 수당 많은 판, 수당도 같으면 파손 적은 판).
struct DayRecord
{
    int attempts = 0;      // 시작한 판 수 (끝까지 간 판 + 처음부터 다시 한 판)
    bool played = false;   // 끝까지 간 판이 하나라도 있나 (정산서에 나오는 날)
    bool cleared = false;
    int lines = 0;
    int pay = 0;
    int breaks = 0;

    int retries() const { return attempts > 1 ? attempts - 1 : 0; }   // 재작업 횟수
};

// 4일 동안의 근무 기록 = 게임 진행 상황.
// 어느 날이 열렸는지, 날마다의 최고 기록, 일당 정산, 엔딩 판정을 맡는다.
// 장면들(근무일 선택·플레이·정산)이 같은 기록을 봐야 하므로 Game이 하나만 들고 참조로 빌려준다.
class WorkLog
{
public:
    static constexpr int kEndingAPay = 100000;      // 엔딩 A 총 수당 기준(원)
    static constexpr int kEndingAMaxBreaks = 6;     // 엔딩 A 총 파손 한도 (해동·중량 충격 포함)

    // dayCount가 1보다 작으면 std::invalid_argument
    explicit WorkLog(int dayCount);

    int dayCount() const { return static_cast<int>(m_days.size()); }

    // 날짜(1부터)의 기록. 없는 날짜면 std::out_of_range
    const DayRecord& day(int day) const;

    // 1일차는 처음부터 열려 있고, 그 뒤는 전날을 클리어해야 열린다
    bool isUnlocked(int day) const;

    // 끝까지 간 판 하나를 기록한다. 그날 기록이 이번 판으로 바뀌었으면 true (결과 창의 '기록 갱신')
    bool record(int day, const DayResult& result);

    // 일시정지 메뉴의 "처음부터": 판 수만 하나 늘린다 (재작업 1회)
    void countRestart(int day);

    bool allCleared() const;
    int playedDays() const;     // 끝까지 간 판이 있는 날 수 (정산서에 나오는 날)
    int totalPay() const;       // 정산서에 나오는 날(played)의 수당 합
    int totalBreaks() const;
    int totalLines() const;
    int totalRetries() const;

    // 그날 일당(원). 클리어: 기본급 + 수당, 실패만 했으면: 기본급의 절반 + 수당, 안 했으면 0
    static long long wage(const DayRecord& record, int baseWage);

    Ending ending() const;

    // 새 게임: 모든 기록을 지운다 (엔딩을 보고 타이틀로 돌아갈 때)
    void reset();

private:
    DayRecord& at(int day);

    std::vector<DayRecord> m_days;
};
