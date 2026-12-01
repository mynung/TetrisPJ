#include "Game.h"
#include <iostream>
using namespace std;

int main()
{

    try
    {
        Game game;   // game 관리자 객체 생성
        game.play(); // 게임 실행
    }
    catch (const exception &e)
    {
        cerr << "비정상적 종료 에러 메시지 : " << e.what() << endl;
        return 1;
    }
    return 0;
}