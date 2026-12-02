#include "GameContext.h"

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <stdexcept>

#include "story/Script.h"

GameContext::GameContext(const std::string& dataFolder)
    : m_stages(createStoryStages())
    , m_workLog(static_cast<int>(m_stages.size()))   // m_stages가 먼저 만들어져야 한다
    , m_sound(dataFolder + "assets/sound/")
    , m_ranking(dataFolder + "ranking.txt")
{
    Script::validate(dayCount());   // 날마다 대사가 다 있는지 확인

    // 난수 씨앗은 게임 시작 때 한 번만
    srand(static_cast<unsigned>(time(nullptr)));
}

std::string GameContext::findDataFolder(const std::string& programPath)
{
    // 실행 파일이 있는 폴더
    const std::size_t slash = programPath.find_last_of("\\/");
    const std::string exeFolder = slash == std::string::npos ? "" : programPath.substr(0, slash + 1);

    // 효과음 파일이 있는 첫 폴더를 데이터 폴더로 쓴다 (exe는 보통 x64\Debug\ 안에 생긴다)
    const std::string candidates[] = {"", exeFolder, exeFolder + "../", exeFolder + "../../"};
    for (const std::string& folder : candidates)
    {
        const std::ifstream probe(folder + "assets/sound/select.wav");
        if (probe.good())
        {
            return folder;
        }
    }
    return "";
}

const Stage& GameContext::stage(int day) const
{
    if (day < 1 || day > dayCount())
    {
        throw std::out_of_range("GameContext::stage: 없는 근무일");
    }
    return m_stages[day - 1];
}

void GameContext::selectDay(int day)
{
    if (day < 1 || day > dayCount())
    {
        throw std::out_of_range("GameContext::selectDay: 없는 근무일");
    }
    m_selectedDay = day;
}

void GameContext::setDemoMode(bool isOn)
{
    if (m_isDemoMode == isOn)
    {
        return;
    }
    m_isDemoMode = isOn;
    m_workLog.reset();   // 시연 기록과 진짜 기록을 섞지 않는다
}

long long GameContext::totalWage() const
{
    long long sum = 0;
    for (int day = 1; day <= dayCount(); ++day)
    {
        sum += WorkLog::wage(m_workLog.day(day), stage(day).baseWage());
    }
    return sum;
}

bool GameContext::canEnterRanking() const
{
    return totalWage() > 0 && !m_isDemoMode;
}

void GameContext::startNewRun()
{
    m_workLog.reset();
    m_lastRank = -1;
}
