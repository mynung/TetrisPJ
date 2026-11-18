#pragma once

#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/select.h>

// Windows 타입 대체 정의
typedef void* HANDLE;
typedef unsigned long DWORD;
#define STD_OUTPUT_HANDLE ((DWORD)-11)

struct COORD {
    short X;
    short Y;
};

inline HANDLE GetStdHandle(DWORD) {
    return nullptr;
}

// 커서 위치 이동 (ANSI 이스케이프 코드)
inline int SetConsoleCursorPosition(HANDLE, COORD pos) {
    printf("\033[%d;%dH", pos.Y + 1, pos.X + 1);
    fflush(stdout);
    return 1;
}

// 콘솔 색상 변경 (Windows 0~15 색상을 macOS 터미널 색상으로 변환)
inline int SetConsoleTextAttribute(HANDLE, int color) {
    static const int ansiColors[16] = {
        30, 34, 32, 36, 31, 35, 33, 37,
        90, 94, 92, 96, 91, 95, 93, 97
    };
    if (color >= 0 && color < 16) {
        printf("\033[%dm", ansiColors[color]);
    } else {
        printf("\033[0m");
    }
    fflush(stdout);
    return 1;
}

// 밀리초(ms) 단위 대기
inline void Sleep(unsigned int ms) {
    usleep(ms * 1000);
}

// 키 입력 여부 확인 (_kbhit)
inline int _kbhit() {
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);

    int ch = getchar();

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);

    if (ch != EOF) {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;
}

// 키 입력 읽기 및 macOS 방향키(\033[A/B/C/D)를 Windows EXT_KEY 코드로 변환
inline int _getche() {
    static int buffered_arrow = 0;
    if (buffered_arrow != 0) {
        int ret = buffered_arrow;
        buffered_arrow = 0;
        return ret;
    }

    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int ch = getchar();

    // macOS 터미널에서 방향키는 ESC (27) -> '[' (91) -> 'A'/'B'/'C'/'D' 순서로 입력됨
    if (ch == 27) {
        int oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
        fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
        int next1 = getchar();
        int next2 = getchar();
        fcntl(STDIN_FILENO, F_SETFL, oldf);

        if (next1 == '[') {
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
            switch (next2) {
                case 'A': buffered_arrow = 0x48; return 224; // KEY_UP
                case 'B': buffered_arrow = 0x50; return 224; // KEY_DOWN
                case 'C': buffered_arrow = 0x4d; return 224; // KEY_RIGHT
                case 'D': buffered_arrow = 0x4b; return 224; // KEY_LEFT
            }
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
}

// system("cls") 호출 시 macOS에서 화면 지우기 실행
#define system(cmd) (std::string(cmd) == "cls" ? std::system("clear") : std::system(cmd))