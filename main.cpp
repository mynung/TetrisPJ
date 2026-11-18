#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <memory>
#include <algorithm>

#ifdef _WIN32
#include <conio.h>
#include <Windows.h>
#else
#include "win_compat.h"
#endif

#include "Board.h"
#include "BoxFactory.h"

//*********************************
// 상수 선언
//*********************************
#define EXT_KEY         0xffffffe0
#define KEY_LEFT        0x4b
#define KEY_RIGHT       0x4d
#define KEY_UP          0x48
#define KEY_DOWN        0x50

//*********************************
// 구조체 및 열거형 선언
//*********************************
struct STAGE {
    int speed;
    int stick_rate;
    int clear_line;
    int normal_ratio;
    int fragile_ratio;
    int frozen_ratio;
};

enum {
    BLACK, DARK_BLUE, DARK_GREEN, DARK_SKY_BLUE,
    DARK_RED, DARK_VOILET, DARK_YELLOW, GRAY,
    DARK_GRAY, BLUE, GREEN, SKY_BLUE,
    RED, VOILET, YELLOW, WHITE
};

//*********************************
// 전역변수 선언 (A хэсгийн классуудаар солигдсон)
//*********************************
int level;
int ab_x, ab_y;
int score;
int lines;
int broken_count;
struct STAGE stage_data[10];

Board board;
std::unique_ptr<Box> cur_box;
std::unique_ptr<Box> next_box;

//*********************************
// 함수 선언
//*********************************
int gotoxy(int x, int y);
void SetColor(int color);
int init();
int show_cur_block(const Box& box);
int erase_cur_block(const Box& box);
int show_total_block();
int show_next_block(const Box& box);
std::unique_ptr<Box> make_new_block();
int move_block(int dropDistance = 1, bool isHardDrop = false);
int show_gameover();
int show_gamestat();
int show_logo();
int input_data();

const char* getCellSymbol(CellType type) {
    switch (type) {
        case CellType::FRAGILE: return "▣";
        case CellType::BROKEN:  return "▒";
        case CellType::FROZEN:  return "▤";
        default:                return "■";
    }
}

int main() {
    int i;
    int is_gameover = 0;
    int keytemp;

    init();
    show_logo();

    while (1) {
        input_data();
        board.reset();
        show_total_block();

        cur_box = make_new_block();
        next_box = make_new_block();
        show_next_block(*next_box);
        show_gamestat();

        for (i = 1; ; i++) {
            if (_kbhit()) {
                keytemp = _getche();
                if (keytemp == EXT_KEY || keytemp == 224) {
                    keytemp = _getche();
                    switch (keytemp) {
                        case KEY_UP: // Wall Kick 회전
                            erase_cur_block(*cur_box);
                            board.tryRotate(*cur_box);
                            show_cur_block(*cur_box);
                            break;

                        case KEY_LEFT:
                            if (!board.checkCollision(*cur_box, cur_box->getX() - 1, cur_box->getY(), cur_box->getAngle())) {
                                erase_cur_block(*cur_box);
                                cur_box->moveBy(-1, 0);
                                show_cur_block(*cur_box);
                            }
                            break;

                        case KEY_RIGHT:
                            if (!board.checkCollision(*cur_box, cur_box->getX() + 1, cur_box->getY(), cur_box->getAngle())) {
                                erase_cur_block(*cur_box);
                                cur_box->moveBy(1, 0);
                                show_cur_block(*cur_box);
                            }
                            break;

                        case KEY_DOWN:
                            is_gameover = move_block(1, false);
                            show_cur_block(*cur_box);
                            break;
                    }
                } else if (keytemp == 32) { // Space: 하드드롭 (낙하 칸수 계산)
                    erase_cur_block(*cur_box);
                    int dropDist = 0;
                    while (!board.checkCollision(*cur_box, cur_box->getX(), cur_box->getY() + 1, cur_box->getAngle())) {
                        cur_box->moveBy(0, 1);
                        dropDist++;
                    }
                    is_gameover = move_block(dropDist, true);
                    show_cur_block(*cur_box);
                }
            }

            if (i % stage_data[level].speed == 0) {
                is_gameover = move_block(1, false);
                show_cur_block(*cur_box);
            }

            // 2~4줄 동시 삭제 시 목표를 넘겨도 클리어되도록 >= 사용
            if (lines >= stage_data[level].clear_line) {
                level++;
                lines = 0;
                show_total_block();
                show_gamestat();
            }

            if (is_gameover == 1) {
                show_gameover();
                SetColor(GRAY);
                is_gameover = 0;
                break;
            }

            gotoxy(77, 23);
            Sleep(15);
            gotoxy(77, 23);
        }
        init();
    }
    return 0;
}

int gotoxy(int x, int y) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD pos;
    pos.Y = y;
    pos.X = x;
    SetConsoleCursorPosition(hConsole, pos);
    return 0;
}

void SetColor(int color) {
    static HANDLE std_output_handle = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(std_output_handle, color);
}

int init() {
    srand((unsigned)time(NULL));
    board.reset();

    level = 0;
    lines = 0;
    score = 0;
    broken_count = 0;
    ab_x = 5;
    ab_y = 1;

    // 1일차 (일반 100%)
    stage_data[0] = {40, 25, 5,  100, 0,  0};
    // 2일차 (일반 70 : 파손주의 15 : 냉동 15)
    stage_data[1] = {30, 20, 12, 70,  15, 15};
    // 3일차 (일반 60 : 파손주의 20 : 냉동 20)
    stage_data[2] = {25, 15, 15, 60,  20, 20};
    // 4일차
    stage_data[3] = {20, 15, 10, 60,  20, 20};

    for (int s = 4; s < 10; s++) {
        stage_data[s] = {std::max(4, 20 - (s - 3) * 3), 12, 20, 60, 20, 20};
    }
    return 0;
}

int show_cur_block(const Box& box) {
    SetColor(static_cast<int>(box.getColor()));
    const char* sym = box.getSymbol().c_str();

    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if ((j + box.getY()) < 0) continue;
            if (box.getCell(j, i) == 1) {
                gotoxy((i + box.getX()) * 2 + ab_x, j + box.getY() + ab_y);
                printf("%s", sym);
            }
        }
    }
    SetColor(BLACK);
    gotoxy(77, 23);
    return 0;
}

int erase_cur_block(const Box& box) {
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if ((j + box.getY()) < 0) continue;
            if (box.getCell(j, i) == 1) {
                gotoxy((i + box.getX()) * 2 + ab_x, j + box.getY() + ab_y);
                printf("  ");
            }
        }
    }
    return 0;
}

int show_total_block() {
    for (int i = 0; i < Board::HEIGHT; i++) {
        for (int j = 0; j < Board::WIDTH; j++) {
            const BoardCell& cell = board.getCell(i, j);
            if (board.isWall(i, j)) {
                SetColor((level % 6) + 1);
            } else {
                SetColor(static_cast<int>(cell.color));
            }

            gotoxy((j * 2) + ab_x, i + ab_y);
            if (cell.type != CellType::EMPTY) {
                printf("%s", getCellSymbol(cell.type));
            } else {
                printf("  ");
            }
        }
    }
    SetColor(BLACK);
    gotoxy(77, 23);
    return 0;
}

std::unique_ptr<Box> make_new_block() {
    const STAGE& st = stage_data[level];
    return BoxFactory::createBox(st.stick_rate, st.normal_ratio, st.fragile_ratio, st.frozen_ratio);
}

int move_block(int dropDistance, bool isHardDrop) {
    erase_cur_block(*cur_box);
    cur_box->moveBy(0, 1);

    if (board.checkCollision(*cur_box)) {
        cur_box->moveBy(0, -1);

        // 파손주의 박스 착지 판정
        if (cur_box->onLand(dropDistance, isHardDrop)) {
            broken_count++;
            score = std::max(0, score - 50);
            show_gamestat();
        }

        // 보드에 고정 (위쪽 경계를 넘어가면 적재 실패 = Game Over)
        if (!board.mergeBox(*cur_box)) {
            return 1;
        }

        // 줄 삭제 및 특수 보너스 계산
        LineClearResult res = board.clearFullLines();
        if (!res.clearedRows.empty()) {
            int count = static_cast<int>(res.clearedRows.size());
            lines += count;

            // 삭제 연출
            for (int row : res.clearedRows) {
                SetColor(BLUE);
                gotoxy(1 * 2 + ab_x, row + ab_y);
                for (int j = 1; j < 13; j++) {
                    printf("□");
                    Sleep(5);
                }
            }

            // 기획안 점수표 적용 (1단:100, 2단:300, 3단:500, 4단:800)
            int baseTable[5] = {0, 100, 300, 500, 800};
            int gained = baseTable[std::min(count, 4)];
            gained += res.safeFragileCells * 10;
            gained += res.frozenBundleLines * 150;
            score += gained;

            show_gamestat();
        }

        show_total_block();

        cur_box = std::move(next_box);
        next_box = make_new_block();
        show_next_block(*next_box);
        return 2;
    }
    return 0;
}

int show_next_block(const Box& box) {
    SetColor((level + 1) % 6 + 1);
    for (int i = 1; i < 7; i++) {
        gotoxy(33, i);
        for (int j = 0; j < 6; j++) {
            if (i == 1 || i == 6 || j == 0 || j == 5) {
                printf("■");
            } else {
                printf("  ");
            }
        }
    }

    // 다음 박스 미리보기 출력
    SetColor(static_cast<int>(box.getColor()));
    const char* sym = box.getSymbol().c_str();
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            if (box.getCell(j, i, 0) == 1) {
                gotoxy((i + 15) * 2 + ab_x, j + 1 + ab_y);
                printf("%s", sym);
            }
        }
    }
    SetColor(GRAY);
    gotoxy(33, 7);
    printf("다음: %-10s", box.getTypeName().c_str());
    return 0;
}

int show_gamestat() {
    SetColor(GRAY);
    gotoxy(35, 9);
    printf("STAGE : %d일차", level + 1);

    gotoxy(35, 11);
    printf("SCORE : %8d", score);

    gotoxy(35, 13);
    int remain = std::max(0, stage_data[level].clear_line - lines);
    printf("남은 단: %7d", remain);

    gotoxy(35, 15);
    printf("파손  : %7d", broken_count);
    return 0;
}

int show_gameover() {
    SetColor(RED);
    gotoxy(15, 8);
    printf("┏━━━━━━━━━━━━━━━━━━━━━━━━━━┓");
    gotoxy(15, 9);
    printf("┃**************************┃");
    gotoxy(15, 10);
    printf("┃*      적재 실패!        *┃");
    gotoxy(15, 11);
    printf("┃**************************┃");
    gotoxy(15, 12);
    printf("┗━━━━━━━━━━━━━━━━━━━━━━━━━━┛");
    Sleep(1000);
    _getche();
    system("cls");
    return 0;
}

int input_data() {
    int i = 0;
    SetColor(GRAY);
    gotoxy(10, 7);
    printf("┏━━━━━━━━━<GAME KEY>━━━━━━━━━┓");
    gotoxy(10, 8);
    printf("┃ UP   : Rotate (Wall Kick)  ┃");
    gotoxy(10, 9);
    printf("┃ DOWN : Soft Drop           ┃");
    gotoxy(10, 10);
    printf("┃ SPACE: Hard Drop (파손주의)┃");
    gotoxy(10, 11);
    printf("┃ LEFT : Move Left           ┃");
    gotoxy(10, 12);
    printf("┃ RIGHT: Move Right          ┃");
    gotoxy(10, 13);
    printf("┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛");

    while (i < 1 || i > 4) {
        gotoxy(10, 3);
        printf("근무일 선택 [1-4]:       \b\b\b\b\b\b\b");
        if (scanf("%d", &i) != 1) {
            while (getchar() != '\n');
        }
    }

    level = i - 1;
    system("cls");
    return 0;
}

int show_logo() {
    gotoxy(13, 3);
    printf("┏━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓");
    Sleep(80);
    gotoxy(13, 4);
    printf("┃◆◆◆  ◆◆◆  ◆◆◆   ◆◆     ◆   ◆◆◆ ┃");
    Sleep(80);
    gotoxy(13, 5);
    printf("┃  ◆    ◆        ◆     ◆ ◆    ◆   ◆     ┃");
    Sleep(80);
    gotoxy(13, 6);
    printf("┃  ◆    ◆◆◆    ◆     ◆◆     ◆     ◆   ┃");
    Sleep(80);
    gotoxy(13, 7);
    printf("┃  ◆    ◆        ◆     ◆ ◆    ◆       ◆ ┃");
    Sleep(80);
    gotoxy(13, 8);
    printf("┃  ◆    ◆◆◆    ◆     ◆  ◆   ◆   ◆◆◆ ┃");
    Sleep(80);
    gotoxy(13, 9);
    printf("┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛");

    gotoxy(28, 20);
    printf("Please Press Any Key~!");

    for (int i = 0; ; i++) {
        if (i % 40 == 0) {
            for (int j = 0; j < 5; j++) {
                gotoxy(18, 14 + j);
                printf("                                                          ");
            }
            NormalBox b1(rand() % 7, BoxFactory::getNormalColorForShape(rand() % 7), 6, 14);
            NormalBox b2(rand() % 7, BoxFactory::getNormalColorForShape(rand() % 7), 12, 14);
            NormalBox b3(rand() % 7, BoxFactory::getNormalColorForShape(rand() % 7), 19, 14);
            NormalBox b4(rand() % 7, BoxFactory::getNormalColorForShape(rand() % 7), 24, 14);
            show_cur_block(b1);
            show_cur_block(b2);
            show_cur_block(b3);
            show_cur_block(b4);
        }
        if (_kbhit()) break;
        Sleep(30);
    }

    _getche();
    system("cls");
    return 0;
}