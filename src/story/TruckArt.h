#pragma once
#include <string>
#include <vector>

#include "../common/GameTypes.h"

// 대화 장면 위쪽에 그리는 트럭 그림 (근무일마다 다르다)
class TruckArt
{
public:
    // day일차 트럭 (그 밖의 값은 엔딩 그림)
    static const std::vector<std::string>& forDay(int day);

    // 그림 색
    static Color colorForDay(int day);

    // 가장 긴 줄의 폭
    static int widthOf(const std::vector<std::string>& art);
};
