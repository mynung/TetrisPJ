// ============================================================================
// win_compat.h
//  macOS / Linux 터미널에서 Windows 콘솔 API(conio.h, Windows.h)를 흉내내는 헤더.
//  InputHandler.cpp·AnsiRenderer.cpp가 _WIN32가 아닐 때만 include한다 (Windows 빌드에는 들어가지 않는다).
//  - gotoxy / SetColor  -> ANSI 이스케이프 시퀀스
//  - _kbhit / _getche   -> termios raw 모드 + select
//  - 방향키(ESC [ A..D) -> Windows 방식(0xE0 + 0x48/0x50/0x4B/0x4D)으로 변환
//  - Sleep, system("cls"), scanf_s 대체
// ============================================================================
#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>

// ---- 최소한의 Windows 타입/상수 (원본 gotoxy/SetColor 컴파일용) -------------
typedef int HANDLE;
typedef struct { short X; short Y; } COORD;
#define STD_OUTPUT_HANDLE 1

static inline HANDLE GetStdHandle(int) { return 1; }

static inline void SetConsoleCursorPosition(HANDLE, COORD pos)
{
	printf("\033[%d;%dH", pos.Y + 1, pos.X + 1);
	fflush(stdout);
}

static inline void SetConsoleTextAttribute(HANDLE, int color)
{
	// Windows 콘솔 색 번호(0~15) -> ANSI 전경색
	static const int ansi[8] = { 0, 4, 2, 6, 1, 5, 3, 7 }; // BGR -> RGB 순서 변환
	int base = ansi[color & 7];
	int bright = (color & 8) ? 1 : 0;
	if (color == 0)
		printf("\033[0;30m");
	else
		printf("\033[0;%dm", (bright ? 90 : 30) + base);
	fflush(stdout);
}

static inline void Sleep(unsigned int ms)
{
	fflush(stdout);
	usleep(ms * 1000);
}

// ---- 터미널 모드 관리 -------------------------------------------------------
static struct termios g_compat_orig;
static int g_compat_raw = 0;
static int g_compat_inited = 0;

static inline void compat_raw_off()
{
	if (g_compat_raw) {
		tcsetattr(STDIN_FILENO, TCSANOW, &g_compat_orig);
		g_compat_raw = 0;
	}
}

static inline void compat_raw_on()
{
	if (!g_compat_raw) {
		struct termios t = g_compat_orig;
		t.c_lflag &= ~(ICANON | ECHO);
		t.c_cc[VMIN] = 1;
		t.c_cc[VTIME] = 0;
		tcsetattr(STDIN_FILENO, TCSANOW, &t);
		g_compat_raw = 1;
	}
}

static inline void compat_restore()
{
	compat_raw_off();
	printf("\033[0m\033[?25h\n");   // 색 초기화 + 커서 보이기
	fflush(stdout);
}

static inline void compat_on_signal(int)
{
	compat_restore();
	_exit(0);
}

#include <signal.h>
__attribute__((constructor)) static void compat_init()
{
	tcgetattr(STDIN_FILENO, &g_compat_orig);
	g_compat_inited = 1;
	setvbuf(stdout, NULL, _IONBF, 0);
	printf("\033[?25l\033[2J\033[H");   // 커서 숨김 + 화면 지우기
	atexit(compat_restore);
	signal(SIGINT, compat_on_signal);
	signal(SIGTERM, compat_on_signal);
}

// ---- 키 입력 ----------------------------------------------------------------
static int g_compat_pending[4];
static int g_compat_npending = 0;

static inline int compat_stdin_ready(int usec)
{
	fd_set fds;
	FD_ZERO(&fds);
	FD_SET(STDIN_FILENO, &fds);
	struct timeval tv = { 0, usec };
	return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0;
}

static inline int _kbhit()
{
	compat_raw_on();
	if (g_compat_npending > 0) return 1;
	return compat_stdin_ready(0);
}

static inline int _getche()
{
	compat_raw_on();
	if (g_compat_npending > 0) {
		int c = g_compat_pending[0];
		memmove(g_compat_pending, g_compat_pending + 1, sizeof(int) * (--g_compat_npending));
		return c;
	}
	unsigned char c;
	if (read(STDIN_FILENO, &c, 1) != 1) return 0;
	if (c == 27 && compat_stdin_ready(20000)) {   // ESC 시퀀스 (방향키)
		unsigned char seq[2];
		if (read(STDIN_FILENO, &seq[0], 1) == 1 && (seq[0] == '[' || seq[0] == 'O')
			&& read(STDIN_FILENO, &seq[1], 1) == 1) {
			int code = 0;
			switch (seq[1]) {
			case 'A': code = 0x48; break;   // UP
			case 'B': code = 0x50; break;   // DOWN
			case 'C': code = 0x4d; break;   // RIGHT
			case 'D': code = 0x4b; break;   // LEFT
			}
			if (code) {
				g_compat_pending[g_compat_npending++] = code;
				return 0xE0;                  // Windows 확장키 접두값. 진짜 _getch처럼 int 224로 돌려준다 ((char)로 바꾸면 macOS에서는 -32가 된다)
			}
		}
		return 27;
	}
	return c;
}
#define _getch _getche

// ---- system("cls") / scanf_s ------------------------------------------------
static inline int compat_system(const char* cmd)
{
	if (strcmp(cmd, "cls") == 0) {
		printf("\033[0m\033[2J\033[H");
		fflush(stdout);
		return 0;
	}
	return system(cmd);
}
#define system(cmd) compat_system(cmd)

// scanf 는 일반(에코) 모드에서 입력받도록 잠시 raw 모드를 끈다
#define scanf_s(...) (compat_raw_off(), printf("\033[?25h"), tcflush(STDIN_FILENO, TCIFLUSH), \
	scanf(__VA_ARGS__))
