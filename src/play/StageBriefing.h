#pragma once
#include <string>
#include <vector>

#include "../stage/Stage.h"

class Renderer;

// 근무 설명 페이지: 오늘의 목표, 기본급, 나오는 박스, 변수(기믹)를 한 화면에 보여준다.
// 근무 시작 전과 일시정지(P) 때 PlayScene이 같은 객체를 그대로 다시 쓴다 (재사용).
//
// 박스·기믹·목표의 설명은 각 클래스가 가상 함수(description, name, describe)로 스스로 알려 준다.
// 그래서 새 박스나 기믹을 추가해도 이 클래스는 고치지 않는다. (다형성)
class StageBriefing
{
public:
    explicit StageBriefing(const Stage& stage);

    // 화면 거의 전체에 설명 창을 덮어 그린다. footer는 맨 아래 안내 ("Enter 근무 시작" 등)
    void draw(Renderer& renderer, const std::string& footer) const;

private:
    // 설명 창에 나올 박스 한 종류
    struct BoxLine
    {
        std::string glyph;
        Color color = Color::Gray;
        std::string name;
        std::vector<std::string> description;   // 폭에 맞게 나눈 줄들
    };

    // 기믹 한 개
    struct GimmickLine
    {
        std::string name;
        std::vector<std::string> description;
    };

    const Stage& m_stage;
    std::vector<BoxLine> m_boxes;
    std::vector<GimmickLine> m_gimmicks;
};
