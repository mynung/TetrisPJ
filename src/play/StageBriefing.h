#pragma once
#include <string>
#include <vector>

#include "../stage/Stage.h"

class Renderer;

// 근무 안내에 나올 박스 한 종류
struct BriefingBoxLine
{
    std::string glyph;
    Color color = Color::Gray;
    std::string name;
    std::vector<std::string> description;
};

// 근무 안내에 나올 기믹 하나
struct BriefingGimmickLine
{
    std::string name;
    std::vector<std::string> description;
};

// 근무 안내 페이지 (목표, 기본급, 박스, 기믹). 설명은 각 클래스의 가상 함수로 받는다
class StageBriefing
{
public:
    explicit StageBriefing(const Stage& stage);

    // 안내 창을 그린다. footer는 맨 아래 안내 줄
    void draw(Renderer& renderer, const std::string& footer) const;

private:
    const Stage& m_stage;
    std::vector<BriefingBoxLine> m_boxes;
    std::vector<BriefingGimmickLine> m_gimmicks;
};
