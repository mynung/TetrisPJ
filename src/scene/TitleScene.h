#pragma once
#include <chrono>
#include <cstddef>

#include "Scene.h"

// 시작 화면. 원본 show_logo()에 해당한다.
// 원본은 Sleep(100)으로 프로그램 전체를 멈춰 가며 로고를 한 줄씩 그렸고, 키 입력을 기다리는 동안 무한 루프를 돌았다.
// 여기서는 "지금 몇 줄까지 보여야 하는지"를 상태로 들고, Game의 메인 루프가 매 프레임 update/render를 불러 줄 때마다 조금씩 진행한다.
// → 장면이 메인 루프를 붙잡지 않으므로 다른 장면과 같은 방식으로 Game이 관리할 수 있다.
class TitleScene : public Scene
{
public:
    void onEnter(Renderer& renderer) override;     // 시작 시각 기록 (로고 등장 애니메이션의 기준점)
    SceneResult update(InputHandler& input) override;  // 시간에 따라 상태 진행 + 아무 키 → Finished
    void render(Renderer& renderer) override;      // 아직 안 그린 로고 줄, 안내 문구, 장식 박스를 그린다

private:
    using Clock = std::chrono::steady_clock;

    // update(로직)와 render(출력)를 나누기 위해 "보여야 할 것"과 "이미 그린 것"을 따로 센다.
    // update는 m_revealedLines만 올리고, render는 m_drawnLines가 따라잡을 때까지만 그린다.
    // → 이미 그린 줄을 매 프레임 다시 출력하지 않는다. (깜빡임 방지)
    std::size_t m_revealedLines = 0;
    std::size_t m_drawnLines = 0;
    bool m_isPromptDrawn = false;

    Clock::time_point m_enteredAt;           // 장면 시작 시각
    Clock::time_point m_lastBoxShuffle;      // 장식 박스를 마지막으로 바꾼 시각
    bool m_needsBoxShuffle = false;          // update가 true로 바꾸면 render가 다시 그리고 false로 돌린다
};
