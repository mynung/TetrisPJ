#pragma once
#include <string>
#include <vector>

#include "WorkLog.h"   // Ending
#include "../common/GameTypes.h"

// 대사를 말하는 사람
enum class Speaker
{
    Narration,    // 지문·독백: 이름 없이 회색 괄호 글
    Me,           // 나 (주인공)
    Senior,       // 오 선배
    Supervisor    // 박 반장
};

// 대사 한 줄 = 대사 창 한 번 (Enter 한 번)
struct DialogueLine
{
    Speaker speaker;
    std::string text;
};

// 근무일 대사가 나오는 때
enum class StoryMoment
{
    Start,   // 근무 시작 전
    Clear,   // 근무 완료 뒤
    Fail     // 적재 실패·시간 초과 뒤
};

// 게임 대사·공략을 데이터로 모은 곳 (객체 없이 static 함수로 쓴다).
// 대사를 고칠 때는 Script.cpp만 고친다.
// 장면(StoryScene)은 대사 목록을 받아 보여 주기만 하고, 어떤 대사인지는 모른다.
class Script
{
public:
    static constexpr int kMaxLineWidth = 70;   // 대사 창 안쪽 폭 (화면 열 수)
    static constexpr int kMaxHintWidth = 56;   // 공략 한 줄 폭 (실패 창·엔딩 화면 안쪽)

    // day일차의 대사. 없는 날짜면 std::out_of_range
    static const std::vector<DialogueLine>& forDay(int day, StoryMoment moment);
    static const std::vector<DialogueLine>& forEnding(Ending ending);

    // day일차 공략 (실패했을 때·엔딩에서 보여준다). 없는 날짜면 std::out_of_range
    static const std::vector<std::string>& hintsForDay(int day);

    static std::string speakerName(Speaker speaker);   // "오 선배" (지문은 빈 문자열)
    static Color speakerColor(Speaker speaker);        // 나 흰색, 오 선배 초록, 박 반장 노랑, 지문 회색
    static std::string endingTitle(Ending ending);     // "그린조아물류의 새 얼굴"

    // 1~dayCount일차와 엔딩 대사·공략이 모두 있고, 빈 줄이나 창보다 긴 줄이 없는지 검사한다.
    // 잘못되면 std::runtime_error → 게임을 시작할 때 원인을 알리고 끝낸다 (플레이 도중에 터지지 않게)
    static void validate(int dayCount);

private:
    static constexpr int kDayCount = 4;   // 대사가 준비된 근무일 수
    static void checkLines(const std::vector<DialogueLine>& lines, const std::string& name);
};
