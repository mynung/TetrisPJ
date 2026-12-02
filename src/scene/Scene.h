#pragma once

// 참조로만 쓰므로 전방 선언
class Renderer;
class InputHandler;

// 장면 종류
enum class SceneType
{
    Title,
    Help,         // 게임 설명
    Settings,     // 설정 (효과음, 시연 모드)
    Ranking,      // 일당 랭킹
    NameInput,    // 랭킹 이름 입력
    DaySelect,    // 근무일 선택
    Story,        // 대사
    Play,         // 상하차 플레이
    FailMenu,     // 실패 메뉴
    Settlement,   // 일당 정산
    Ending        // 엔딩 제목
};

// 장면이 매 프레임 Game에게 알리는 결과 (다음 장면은 Game이 정한다)
enum class SceneResult
{
    Ongoing,     // 아직 진행 중
    Finished,    // 할 일이 끝남
    Cleared,     // 그날 목표 달성
    Failed,      // 적재 실패, 시간 초과
    Retry,       // 같은 근무일 다시 하기
    Back,        // 한 단계 뒤로
    LeaveWork,   // 퇴근하기
    ShowHelp,
    ShowRanking,
    ShowSettings,
    Quit
};

// 모든 장면의 공통 인터페이스. 매 프레임 자기 화면 전체를 그린다 (바뀐 칸만 출력된다)
class Scene
{
public:
    // 자식 소멸자까지 불리도록
    virtual ~Scene() = default;

    // 장면에 들어올 때 한 번
    virtual void onEnter() {}

    // 매 프레임: 입력과 상태 변경. 계속 이 장면이면 Ongoing
    virtual SceneResult update(InputHandler& input) = 0;

    // 매 프레임 update 다음: 그리기만 한다
    virtual void render(Renderer& renderer) const = 0;

    // 장면을 떠나기 직전 한 번
    virtual void onExit() {}
};
