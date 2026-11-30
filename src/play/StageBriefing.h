#pragma once
#include <string>
#include <vector>

#include "../stage/Stage.h"

class Renderer;

// 근무 안내에 나올 박스 한 종류 (글자·색·이름 + 폭에 맞게 나눈 설명 줄들)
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

// 근무 안내 페이지: 오늘의 목표, 기본급, 나오는 박스, 변수(기믹)를 한 화면에 보여 준다.
// 근무 시작 전과 일시정지(P) 때 PlayScene이 같은 객체를 그대로 다시 쓴다.
//
// 박스·기믹·목표의 설명은 각 클래스가 가상 함수(description, name, describe)로 스스로 알려 준다.
// 그래서 새 박스나 기믹을 추가해도 이 클래스는 고치지 않는다.
class StageBriefing
{
public:
    explicit StageBriefing(const Stage& stage);

    // 화면 거의 전체에 안내 창을 덮어 그린다. footer는 맨 아래 안내 ("Enter 근무 시작" 등)
    // 박스·기믹이 많아 자리가 모자라면 설명을 첫 줄만 보여 준다 (아래 안내 줄과 겹치지 않게)
    void draw(Renderer& renderer, const std::string& footer) const;

private:
    const Stage& m_stage;
    std::vector<BriefingBoxLine> m_boxes;
    std::vector<BriefingGimmickLine> m_gimmicks;
};
