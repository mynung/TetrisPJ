#pragma once
#include <string>
#include <vector>

#include "WorkLog.h"   // Ending

// 랭킹 한 줄: 이름, 받은 일당 합계, 엔딩
struct RankEntry
{
    std::string name;
    long long wage = 0;
    Ending ending = Ending::C;
};

// 일당 랭킹 (상위 10명). 파일에 저장해서 게임을 껐다 켜도 남는다.
//
// 파일은 "이름 일당 엔딩" 한 줄에 한 명 (예: "MINHONG 512300 A").
// 파일이 없거나 잘못된 줄이 있어도 게임은 멈추지 않는다: 읽을 수 있는 줄만 쓰고 나머지는 버린다.
// 저장에 실패해도(쓰기 금지 폴더 등) 이번 실행 동안은 메모리에 남아 화면에 보인다.
class Ranking
{
public:
    static constexpr int kMaxEntries = 10;       // 보여 주고 저장하는 인원
    static constexpr int kMaxNameLength = 8;     // 이름 최대 글자 수 (영문·숫자)

    // filePath의 랭킹을 읽어 온다. 파일이 없으면 빈 랭킹
    explicit Ranking(const std::string& filePath = "ranking.txt");

    // 새 기록을 넣고 파일에 저장한다. 들어간 순위(0부터)를 돌려주고, 10위 안에 못 들면 -1.
    // 이름이 isValidName이 아니면 std::invalid_argument
    int add(const RankEntry& entry);

    const std::vector<RankEntry>& entries() const { return m_entries; }   // 일당 많은 순
    bool hasSaveError() const { return m_hasSaveError; }                  // 마지막 저장이 실패했나

    // 1~8글자의 영문 대·소문자, 숫자인가
    static bool isValidName(const std::string& name);

    static char endingLetter(Ending ending);   // Ending::A → 'A'

private:
    void load();
    bool save() const;
    int insertSorted(const RankEntry& entry);   // 일당 순서 자리에 넣는다. 들어간 순위, 10위 밖이면 -1
    static bool parseLine(const std::string& line, RankEntry& entry);   // 한 줄 해석. 잘못된 줄이면 false

    std::string m_filePath;
    std::vector<RankEntry> m_entries;
    bool m_hasSaveError = false;
};
