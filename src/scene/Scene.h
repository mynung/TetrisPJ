#pragma once

// Scene은 Renderer/InputHandler를 참조로만 쓰므로 #include 대신 전방 선언으로 충분하다.
// (헤더끼리 서로 include하는 의존을 줄이기 위함)
class Renderer;
class InputHandler;

// 장면 전환 신호.
// Scene은 다른 Scene 클래스를 전혀 모르고, "다음에 갈 곳"을 이 ID로만 알린다.
// 실제 장면 객체 생성은 Game이 담당한다.
enum class SceneId
{
    Stay,   // 현재 장면 유지 (전환 없음)
    Title,
    Story,
    Play,
    Ending,
    Quit    // 게임 종료
};

// 모든 장면(Title, Story, Play, Ending)의 공통 인터페이스.
// Game은 이 클래스만 알고, 지금 장면이 구체적으로 무엇인지는 모른다. (다형성)
class Scene
{
public:
    // Game이 unique_ptr<Scene>으로 자식 장면을 지울 때
    // 자식 소멸자까지 제대로 불리도록 가상 소멸자가 필요하다.
    virtual ~Scene() = default;

    // 장면에 처음 들어올 때 1번 호출.
    // 고정 배경(테두리, 제목 등)을 그린다. 화면 전체 지우기는 호출 전에 Game이 해 둔다.
    // 할 일이 없는 장면도 있으므로 기본 구현은 비워 둔다.
    virtual void onEnter(Renderer& /*renderer*/) {}

    // 매 프레임 호출: 입력 처리 + 상태 변경 (로직 담당, 출력하지 않음)
    // 반환값: 전환할 장면 ID. 그대로 있으려면 SceneId::Stay
    virtual SceneId update(InputHandler& input) = 0;

    // 매 프레임 update 다음에 호출: 바뀐 부분만 그린다. (출력 담당)
    virtual void render(Renderer& renderer) = 0;

    // 장면을 떠나기 직전 1번 호출 (사운드 정지 등). 기본은 아무것도 안 함.
    virtual void onExit() {}
};
