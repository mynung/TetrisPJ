#pragma once

// 팀 공통 타입: 색, 좌표, 키 입력 명령, 효과음 이름.
// 규칙 쪽(Board·Box·Gimmick)과 입출력 쪽(Renderer·InputHandler·SoundManager)이 같이 쓰므로 한 파일에 모은다.

// 콘솔 16색. 숫자는 Windows 콘솔 색 번호와 같다 (0 검정 ~ 15 흰색)
enum class Color
{
    Black = 0,
    DarkBlue,
    DarkGreen,
    DarkSkyBlue,
    DarkRed,
    DarkViolet,
    DarkYellow,
    Gray,
    DarkGray,
    Blue,
    Green,
    SkyBlue,
    Red,
    Violet,
    Yellow,
    White
};

// 화면·게임판 좌표. x는 오른쪽으로, y는 아래쪽으로 커진다 (콘솔과 같은 방향)
struct Point
{
    int x = 0;
    int y = 0;
};

constexpr Point operator+(Point a, Point b)
{
    return { a.x + b.x, a.y + b.y };
}

constexpr bool operator==(Point a, Point b)
{
    return a.x == b.x && a.y == b.y;
}

constexpr bool operator!=(Point a, Point b)
{
    return !(a == b);
}

// InputHandler가 키 하나를 번역한 결과.
// 방향키·Enter·Esc처럼 장면마다 뜻이 다른 키는 키 이름으로 둔다 (↑는 플레이 중 회전, 메뉴에서는 위로).
// P·C·F처럼 어디서나 뜻이 하나뿐인 키만 뜻으로 이름을 지었다.
enum class Command
{
    None,       // 꺼낸 키 없음
    Left,       // ← : 왼쪽 이동 / 메뉴 왼쪽
    Right,      // → : 오른쪽 이동 / 메뉴 오른쪽
    Up,         // ↑ : 플레이 중 회전 / 메뉴 위로
    Down,       // ↓ : 플레이 중 한 칸 내리기 / 메뉴 아래로
    Drop,       // Space : 바닥까지 한 번에 내리기 / 대사 넘기기
    Confirm,    // Enter : 대사 넘기기 / 메뉴 선택
    Pause,      // P : 일시정지·해제
    Cancel,     // Esc : 일시정지 메뉴 / 뒤로
    Backspace,  // Backspace : 이름 한 글자 지우기
    DemoClear,  // C : 시연 모드에서 즉시 클리어
    DemoFail,   // F : 시연 모드에서 즉시 실패
    Other       // 그 밖의 키. 글자·숫자였으면 InputHandler::lastChar()로 알 수 있다
};

// 효과음 이름. 파일 이름은 SoundManager.cpp에 있다.
// 기믹처럼 규칙 쪽 코드도 소리를 고르므로 SoundManager.h가 아니라 이 공통 파일에 둔다
enum class Sfx
{
    Select,       // 메뉴 이동, Enter
    Lock,         // 박스 고정
    Clear,        // 줄 삭제(출고)
    Break,        // 파손·해동·중량 충격
    Bonus,        // 안전 적재, 냉동 묶음
    StageClear,   // 근무일 완료
    StageFail,    // 적재 실패, 시간 초과
    SpeedUp,      // 컨베이어 가속
    Supervisor,   // 반장 순찰 예고
    Tick,         // 남은 시간 10초 이하 매초
    Dialog,       // 대사 넘길 때
    Ending,       // 엔딩 제목 표시
    Count         // 개수 세기용 (소리 아님)
};

// 게임판(트럭 짐칸) 크기: 가로 12칸 × 세로 20칸
constexpr int kBoardWidth = 12;
constexpr int kBoardHeight = 20;
