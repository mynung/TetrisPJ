#include "GameContext.h"

#include <cstdlib>    // srand
#include <ctime>      // time
#include <fstream>
#include <stdexcept>

#include "story/Script.h"

GameContext::GameContext(const std::string& dataFolder)
    : m_stages(createStoryStages())                  // 스테이지 수치 검사는 Stage 생성자가 한다
    , m_workLog(static_cast<int>(m_stages.size()))   // m_stages가 먼저 선언되어 있어 먼저 만들어진다
    , m_sound(dataFolder + "assets/sound/")
    , m_ranking(dataFolder + "ranking.txt")
{
    Script::validate(dayCount());   // 날마다 시작·클리어·실패 대사가 다 있는지 시작할 때 확인

    // 난수 씨앗은 게임 시작 때 한 번만 (원본과 같은 rand() 방식)
    srand(static_cast<unsigned>(time(nullptr)));
}

std::string GameContext::findDataFolder(const std::string& programPath)
{
    // 실행 파일이 있는 폴더: 경로의 마지막 '\' 또는 '/'까지
    const std::size_t slash = programPath.find_last_of("\\/");
    const std::string exeFolder = slash == std::string::npos ? "" : programPath.substr(0, slash + 1);

    // 효과음 파일 하나가 보이는 첫 폴더를 데이터 폴더로 쓴다.
    // exe는 보통 프로젝트폴더\x64\Debug\에 생기므로 두 단계 위가 프로젝트 폴더다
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
    m_workLog.reset();   // 시연 판 기록과 진짜 기록을 섞지 않는다 (잠금도 처음 상태로)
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
