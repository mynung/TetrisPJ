#pragma once
#include <chrono>
#include <memory>
#include <vector>

#include "ClearCondition.h"

// 스테이지 하나의 설정값. 원본 struct STAGE { speed, stick_rate, clear_line }에 해당한다.
// 원본과 달리 클리어 조건을 숫자(clear_line)가 아니라 ClearCondition 객체로 들고 있어서
// 스테이지마다 다른 종류의 목표를 줄 수 있다.
//
// 진행 상황(지운 줄 수, 경과 시간)은 여기 두지 않고 PlayScene이 들고 있다.
// Stage는 "규칙"만 담고 플레이 중에 바뀌지 않는다. → 모든 멤버 함수가 const
class Stage
{
public:
    // dropInterval이 0 이하, stickRate가 0~99 밖, clearCondition이 nullptr이면 std::invalid_argument
    Stage(std::chrono::milliseconds dropInterval,
          int stickRate,
          std::unique_ptr<ClearCondition> clearCondition);

    // 자동 낙하 간격.
    // 원본 speed는 "몇 프레임마다 내릴지"라서 PC 속도에 따라 실제 속도가 달라졌다. 여기서는 실제 시간으로 저장한다.
    std::chrono::milliseconds dropInterval() const { return m_dropInterval; }

    // 막대 박스가 나올 확률 기준값 (원본 stick_rate, 0~99). BoxFactory(A)가 사용한다.
    int stickRate() const { return m_stickRate; }

    // 참조로 돌려준다: Stage가 계속 소유하고, 쓰는 쪽은 빌려 보기만 한다.
    const ClearCondition& clearCondition() const { return *m_clearCondition; }

private:
    std::chrono::milliseconds m_dropInterval;
    int m_stickRate;
    std::unique_ptr<ClearCondition> m_clearCondition;  // 조건은 스테이지마다 하나, 주인도 하나 → unique_ptr
};

// 원본 init()의 stage_data[10]과 같은 10개 스테이지를 만든다.
// 스테이지 데이터를 init() 안에 하드코딩하지 않고 별도 함수로 분리했다.
// 나중에 파일에서 읽거나 스토리 스테이지 구성으로 바꿀 때 이 함수만 교체하면 된다.
std::vector<Stage> createOriginalStages();
