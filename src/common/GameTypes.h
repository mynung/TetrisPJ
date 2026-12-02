#pragma once

// 여러 클래스가 같이 쓰는 타입

// 콘솔 16색 (Windows 콘솔 색 번호)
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

// 좌표. y는 아래로 커진다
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

// InputHandler가 번역한 키
enum class Command
{
    None,
    Left,
    Right,
    Up,
    Down,
    Drop,       // Space
    Confirm,    // Enter
    Pause,      // P
    Cancel,     // Esc
    Backspace,
    DemoClear,  // C (시연)
    DemoFail,   // F (시연)
    Other       // 그 밖의 키 (글자는 lastChar())
};

// 효과음 이름 (파일 이름은 SoundManager.cpp)
enum class Sfx
{
    Select,       // 메뉴 이동, Enter
    Lock,         // 박스 고정
    Clear,        // 줄 삭제(출고)
    Break,        // 파손, 해동, 중량 충격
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

constexpr int kBoardWidth = 12;
constexpr int kBoardHeight = 20;
