#pragma once
#include <string>
#include <vector>

#include "WorkLog.h"

// 랭킹 한 줄 (이름, 일당 합계, 엔딩)
struct RankEntry
{
    std::string name;
    long long wage = 0;
    Ending ending = Ending::C;
};

// 일당 랭킹 (상위 10명, 파일에 저장). 잘못된 줄은 버린다
class Ranking
{
public:
    static constexpr int kMaxEntries = 10;
    static constexpr int kMaxNameLength = 8;     // 영문, 숫자

    // 파일에서 읽어 온다 (없으면 빈 랭킹)
    explicit Ranking(const std::string& filePath = "ranking.txt");

    // 새 기록을 넣고 저장한다. 순위(0부터), 10위 밖이면 -1
    int add(const RankEntry& entry);

    const std::vector<RankEntry>& entries() const { return m_entries; }   // 일당 많은 순
    bool hasSaveError() const { return m_hasSaveError; }

    // 1~8글자 영문, 숫자인가
    static bool isValidName(const std::string& name);

    static char endingLetter(Ending ending);

private:
    void load();
    bool save() const;
    int insertSorted(const RankEntry& entry);
    static bool parseLine(const std::string& line, RankEntry& entry);

    std::string m_filePath;
    std::vector<RankEntry> m_entries;
    bool m_hasSaveError = false;
};
