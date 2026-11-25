#pragma once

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


// x: 오른쪽으로 증가, y: 아래쪽으로 증가 (콘솔과 같은 방향)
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

// InputHandler가 키 입력을 번역한 결과.
// → 키 배치를 바꾸거나 macOS 터미널을 지원해도 Scene 코드는 그대로 둘 수 있다.
//
// Command는 "어떤 버튼을 눌렀나"까지만 담고, 그 버튼이 무슨 뜻인지는 장면이 정한다.
// 같은 ↑ 키가 플레이 중에는 회전, 메뉴에서는 위로 이동이기 때문이다.
// (키 이름으로 두면 InputHandler가 지금 어느 장면인지 몰라도 번역할 수 있다)
enum class Command
{
    None,       // 이번에 꺼낸 키 없음
    Left,       // ← : 왼쪽 이동
    Right,      // → : 오른쪽 이동
    Up,         // ↑ : 플레이 중 회전 / 메뉴 위로
    Down,       // ↓ : 플레이 중 한 칸 내리기 / 메뉴 아래로
    Drop,       // Space : 바닥까지 한 번에 내리기
    Confirm,    // Enter : 대사 넘기기 / 메뉴 선택
    Pause,      // P : 일시정지·해제
    Cancel,     // Esc : 일시정지 메뉴 / 뒤로 / 타이틀에서 종료
    Backspace,  // ← 지우기 : 이름 입력
    DemoClear,  // C : 시연 모드에서 즉시 클리어
    DemoFail,   // F : 시연 모드에서 즉시 실패
    Other       // 그 밖의 키 ("아무 키나 누르세요" 같은 곳에서만 의미가 있다)
};

// 박스를 쌓을 수 있는 영역의 크기.
// 벽을 배열 안에 둘지, 범위 검사로 처리할지는 Board가 내부에서 정한다.
constexpr int kBoardWidth = 12;
constexpr int kBoardHeight = 20;
