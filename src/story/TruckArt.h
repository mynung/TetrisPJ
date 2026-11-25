#pragma once
#include <string>
#include <vector>

#include "../common/GameTypes.h"

// 대화 장면 위쪽에 그리는 트럭 그림. 근무일마다 다른 트럭이 나온다 (이야기 분위기 전달용).
// 그림 데이터와 그리는 코드(StoryScene)를 나눠서, 그림만 바꾸거나 날짜를 늘릴 때 이 파일만 고친다.
class TruckArt
{
public:
    // day일차의 트럭 (1~4). 그 밖의 값(0 등)은 엔딩 그림
    static const std::vector<std::string>& forDay(int day);

    // 그림 색 (1일차 밤 회색, 2일차 냉동 하늘색 ...)
    static Color colorForDay(int day);

    // 그림에서 가장 긴 줄의 폭 → 그림 전체를 한 덩어리로 가운데에 놓을 때 쓴다
    static int widthOf(const std::vector<std::string>& art);
};
