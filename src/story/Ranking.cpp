#include "Ranking.h"

#include <algorithm>   // upper_bound, all_of [14주]
#include <fstream>
#include <sstream>
#include <stdexcept>

Ranking::Ranking(const std::string& filePath)
    : m_filePath(filePath)
{
    load();
}

int Ranking::add(const RankEntry& entry)
{
    if (!isValidName(entry.name))
    {
        throw std::invalid_argument("Ranking::add: 이름은 영문·숫자 1~8글자");
    }

    const int index = insertSorted(entry);
    if (index >= 0)
    {
        m_hasSaveError = !save();
    }
    return index;
}

int Ranking::insertSorted(const RankEntry& entry)
{
    // 일당이 많은 순서(내림차순)를 지키는 자리. 같은 일당이면 먼저 들어온 사람이 위 → 같은 값들의 뒤 = upper_bound
    // [13주] 람다 byWageDesc: 두 기록을 받아 a가 b보다 앞이면(일당이 더 많으면) true를 돌려주는 이름 없는 함수
    const auto byWageDesc = [](const RankEntry& a, const RankEntry& b) { return a.wage > b.wage; };
    const auto it = std::upper_bound(m_entries.begin(), m_entries.end(), entry, byWageDesc);
    const int index = static_cast<int>(it - m_entries.begin());
    if (index >= kMaxEntries)
    {
        return -1;   // 10위 밖
    }
    m_entries.insert(it, entry);
    if (static_cast<int>(m_entries.size()) > kMaxEntries)
    {
        m_entries.pop_back();
    }
    return index;
}

bool Ranking::isValidName(const std::string& name)
{
    if (name.empty() || static_cast<int>(name.length()) > kMaxNameLength)
    {
        return false;
    }
    return std::all_of(name.begin(), name.end(), [](char c) {
        const bool isLetter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        const bool isDigit = c >= '0' && c <= '9';
        return isLetter || isDigit;
    });
}

char Ranking::endingLetter(Ending ending)
{
    switch (ending)
    {
    case Ending::A:
        return 'A';
    case Ending::B:
        return 'B';
    case Ending::C:
        break;
    }
    return 'C';
}

void Ranking::load()
{
    std::ifstream file(m_filePath);
    if (!file)
    {
        return;   // 처음 실행이라 파일이 없다 → 빈 랭킹
    }
    std::string line;
    bool isFirstLine = true;
    while (std::getline(file, line))
    {
        // 메모장 같은 편집기가 파일 맨 앞에 붙이는 UTF-8 표시(BOM, 3바이트)는 이름이 아니므로 떼고 읽는다
        if (isFirstLine && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
        {
            line.erase(0, 3);
        }
        isFirstLine = false;

        RankEntry entry;
        if (parseLine(line, entry))
        {
            insertSorted(entry);   // 파일 순서가 틀려도 일당 순으로 다시 놓인다
        }
    }
}

bool Ranking::save() const
{
    std::ofstream file(m_filePath);
    if (!file)
    {
        return false;
    }
    for (const RankEntry& entry : m_entries)
    {
        file << entry.name << ' ' << entry.wage << ' ' << endingLetter(entry.ending) << '\n';
    }
    return static_cast<bool>(file);
}

bool Ranking::parseLine(const std::string& line, RankEntry& entry)
{
    // 누가 파일을 직접 고쳐서 이상한 값이 들어 있어도 게임이 죽지 않게 하나씩 확인한다
    std::istringstream in(line);
    std::string name;
    long long wage = 0;
    std::string endingText;
    std::string extra;
    if (!(in >> name >> wage >> endingText) || (in >> extra))
    {
        return false;   // 칸이 모자라거나, 일당이 숫자가 아니거나, 뒤에 칸이 더 있음
    }
    if (!isValidName(name) || wage < 0 || endingText.length() != 1)
    {
        return false;
    }
    const char ending = endingText[0];
    if (ending == 'A')
    {
        entry.ending = Ending::A;
    }
    else if (ending == 'B')
    {
        entry.ending = Ending::B;
    }
    else if (ending == 'C')
    {
        entry.ending = Ending::C;
    }
    else
    {
        return false;
    }
    entry.name = name;
    entry.wage = wage;
    return true;
}
