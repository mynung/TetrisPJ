#pragma once
#include <string>
#include <vector>

#include "WorkLog.h"
#include "../common/GameTypes.h"

// 대사를 말하는 사람
enum class Speaker
{
    Narration,    // 지문, 독백
    Me,           // 나 (주인공)
    Senior,       // 오 선배
    Supervisor    // 박 반장
};

// 대사 한 줄 (Enter 한 번)
struct DialogueLine
{
    Speaker speaker;
    std::string text;
};

// 근무일 대사가 나오는 때
enum class StoryMoment
{
    Start,
    Clear,
    Fail
};

// 대사, 공략 데이터 (static 함수). 대사는 Script.cpp만 고친다
class Script
{
public:
    static constexpr int kMaxLineWidth = 70;   // 대사 창 안쪽 폭 (화면 열 수)
    static constexpr int kMaxHintWidth = 56;   // 공략 한 줄 폭 (실패 창, 엔딩 화면 안쪽)

    // day일차의 대사
    static const std::vector<DialogueLine>& forDay(int day, StoryMoment moment);
    static const std::vector<DialogueLine>& forEnding(Ending ending);

    // day일차 공략
    static const std::vector<std::string>& hintsForDay(int day);

    static std::string speakerName(Speaker speaker);
    static Color speakerColor(Speaker speaker);
    static std::string endingTitle(Ending ending);

    // 대사, 공략이 다 있고 창보다 긴 줄이 없는지 검사한다 (잘못되면 std::runtime_error)
    static void validate(int dayCount);

private:
    static constexpr int kDayCount = 4;   // 대사가 준비된 근무일 수
    static void checkLines(const std::vector<DialogueLine>& lines, const std::string& name);
};
