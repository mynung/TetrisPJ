#pragma once
#include <chrono>
#include <string_view>

// 스테이지 진행 상황 스냅숏. PlayScene이 매 프레임 채워서 ClearCondition에 넘긴다.
// 조건마다 필요한 정보가 다르므로(줄 수, 경과 시간 ...) 하나의 구조체로 묶어서 넘긴다.
// 새 조건에 정보가 더 필요하면(예: 하차 스테이지의 "빼낸 목표 박스 수") 필드만 추가하면 되고,
// 기존 조건 클래스와 가상 함수 시그니처는 바뀌지 않는다.
struct StageProgress
{
    int clearedLines = 0;                    // 이 스테이지에서 지운 줄 수
    std::chrono::milliseconds elapsed{ 0 };  // 이 스테이지가 시작된 뒤 지난 시간
};

// 스테이지 목표의 공통 인터페이스.
// 원본은 "clear_line == lines" 한 가지 조건만 main()에 박혀 있었다.
// 목표를 클래스로 분리하면 줄 수 / 제한 시간 / 특정 박스 제거 같은 스테이지를
// PlayScene 수정 없이 조건 클래스만 추가해서 만들 수 있다. (다형성)
class ClearCondition
{
public:
    // Stage가 unique_ptr<ClearCondition>으로 자식 객체를 지우므로 가상 소멸자가 필요하다.
    virtual ~ClearCondition() = default;

    // 목표 달성 여부. true면 PlayScene이 다음 스테이지로 넘어간다.
    virtual bool isCleared(const StageProgress& progress) const = 0;

    // 실패 여부 (예: 제한 시간 초과). 대부분의 조건은 실패가 없으므로 기본은 false.
    // 보드가 꼭대기까지 차는 게임 오버는 조건과 상관없이 PlayScene이 따로 판정한다.
    virtual bool isFailed(const StageProgress& /*progress*/) const { return false; }

    // 점수판에 표시할 항목 이름과 남은 양. (원본 show_gamestat의 "LINES"와 clear_line - lines)
    // PlayScene은 조건의 종류를 모른 채 이 두 함수로 점수판을 그릴 수 있다.
    virtual std::string_view label() const = 0;
    virtual int remaining(const StageProgress& progress) const = 0;
};
