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
enum class Command
{
    None,       // 이번 프레임에 입력 없음
    MoveLeft,
    MoveRight,
    SoftDrop,   // 아래 방향키: 한 칸 내리기
    Rotate,     // 위 방향키
    HardDrop,   // 스페이스바: 바닥까지 내리기
    Confirm     // 그 밖의 키: 타이틀·스토리 화면 넘기기 ("아무 키나 누르세요")
};

// 박스를 쌓을 수 있는 영역의 크기.
// 벽을 배열 안에 둘지, 범위 검사로 처리할지는 Board가 내부에서 정한다.
constexpr int kBoardWidth = 12;
constexpr int kBoardHeight = 20;
