#include <iostream>
#include <string>

#include "Game.h"

int main(int argc, char* argv[])
{
    Game::prepareConsole();   // 한글 오류 메시지가 깨지지 않게 콘솔 출력 인코딩부터 맞춘다

    try
    {
        // 효과음·랭킹 파일은 실행 파일 위치로 찾는다 → VS에서 F5로 실행해도, exe를 더블클릭해도 같은 파일을 쓴다
        Game game(GameContext::findDataFolder(argc > 0 ? argv[0] : ""));   // 데이터 검사·콘솔 준비도 여기서 한다
        game.play();   // 메인 루프
        return 0;
    }
    catch (const std::exception& e)
    {
        // 여기 올 때는 game이 이미 소멸해서 콘솔 색·커서가 원래대로 돌아온 뒤다
        std::cerr << std::endl << "오류로 게임을 끝냅니다: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << std::endl << "알 수 없는 오류로 게임을 끝냅니다." << std::endl;
    }
    // 창이 바로 닫히면 메시지를 읽을 수 없으므로 Enter를 기다린다
    std::cerr << "Enter를 누르면 창을 닫습니다.";
    std::string line;
    std::getline(std::cin, line);
    return 1;
}
