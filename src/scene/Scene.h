#pragma once

// Scene은 Renderer/InputHandler를 참조로만 쓰므로 #include 대신 전방 선언으로 충분하다.
// (헤더끼리 서로 include하는 의존을 줄이기 위함)
class Renderer;
class InputHandler;

// 장면의 종류. Game이 "어떤 장면 객체를 만들지" 정할 때 쓴다.
enum class SceneType
{
    Title,        // 타이틀
    Help,         // 게임 설명
    Settings,     // 설정 (효과음, 시연 모드)
    Ranking,      // 일당 랭킹
    NameInput,    // 엔딩 뒤 랭킹에 남길 이름 입력
    DaySelect,    // 근무일 선택 (클리어한 날 다음 날이 열림)
    Story,        // 대사 (근무 시작·클리어·실패, 엔딩)
    Play,         // 상하차 플레이
    FailMenu,     // 실패 뒤 [다시 하기] [근무일 선택]
    Settlement,   // 일당 정산
    Ending        // 엔딩 제목
};

// 장면이 매 프레임 Game에게 알려 주는 결과.
// 장면은 "다음에 어디로 갈지"는 모르고 "나는 지금 어떤 상태인지"만 알린다.
// 다음 장면은 Game이 이 결과를 보고 정한다. (장면끼리 서로를 몰라도 된다)
enum class SceneResult
{
    Ongoing,     // 아직 진행 중 (대부분의 프레임)
    Finished,    // 이 장면의 할 일이 끝남 (타이틀 시작, 근무일 선택, 대사 끝, 정산 확인 ...)
    Cleared,     // 그날 목표 달성
    Failed,      // 적재 실패·시간 초과
    Retry,       // 같은 근무일 다시 하기
    Back,        // 한 단계 뒤로 (근무일 선택으로, 타이틀로)
    LeaveWork,   // 퇴근하기 → 정산
    ShowHelp,    // 타이틀에서 게임 설명을 고름
    ShowRanking, // 타이틀에서 랭킹을 고름
    ShowSettings,// 타이틀에서 설정을 고름
    Quit         // 프로그램 종료 요청
};

// 모든 장면의 공통 인터페이스.
// Game은 이 클래스만 알고, 지금 장면이 구체적으로 무엇인지는 모른다. 가상 함수로 부르면 장면마다 자기 함수가 불린다.
//
// 그리기 규칙: Game이 매 프레임 화면 버퍼를 비운 뒤 render를 부르므로, 장면은 매번 자기 화면 전체를 그린다.
// 실제 콘솔에는 Renderer가 바뀐 칸만 출력하므로(더블 버퍼링) 전체를 다시 그려도 깜빡이지 않는다.
// → 장면이 "무엇을 이미 그렸는지" 기억할 필요가 없어 코드가 단순해진다.
class Scene
{
public:
    // Game이 unique_ptr<Scene>으로 자식 장면을 지울 때
    // 자식 소멸자까지 제대로 불리도록 가상 소멸자가 필요하다.
    virtual ~Scene() = default;

    // 장면에 처음 들어올 때 1번 호출 (타이머 시작 등). 할 일이 없는 장면도 있으므로 기본은 비워 둔다.
    virtual void onEnter() {}

    // 매 프레임 호출: 입력 처리 + 상태 변경 (로직 담당, 출력하지 않음)
    // 반환값: 이번 프레임의 결과. 계속 이 장면에 있으려면 SceneResult::Ongoing
    virtual SceneResult update(InputHandler& input) = 0;

    // 매 프레임 update 다음에 호출: 지금 상태를 그린다. (출력 담당, 상태를 바꾸지 않음)
    virtual void render(Renderer& renderer) const = 0;

    // 장면을 떠나기 직전 1번 호출. 기본은 아무것도 안 함.
    virtual void onExit() {}
};
