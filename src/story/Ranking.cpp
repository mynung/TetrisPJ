#include "Ranking.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

Ranking::Ranking(std::string filePath)
    : m_filePath(std::move(filePath))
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
    // 일당이 많은 순서를 지키도록 들어갈 자리를 찾는다. 같은 일당이면 먼저 들어온 사람이 위
    int index = 0;
    while (index < static_cast<int>(m_entries.size()) && m_entries[index].wage >= entry.wage)
    {
        ++index;
    }
    if (index >= kMaxEntries)
    {
        return -1;   // 10위 밖
    }
    m_entries.insert(m_entries.begin() + index, entry);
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
    for (char c : name)
    {
        const bool isLetter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        const bool isDigit = c >= '0' && c <= '9';
        if (!isLetter && !isDigit)
        {
            return false;
        }
    }
    return true;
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
    while (std::getline(file, line))
    {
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
    char ending = 0;
    if (!(in >> name >> wage >> ending))
    {
        return false;   // 칸이 모자라거나 일당이 숫자가 아님
    }
    if (!isValidName(name) || wage < 0)
    {
        return false;
    }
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
