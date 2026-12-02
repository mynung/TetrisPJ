#include <iostream>
#include <string>

#include "Game.h"

int main(int argc, char* argv[])
{
    Game::prepareConsole();   // 한글 오류 메시지가 깨지지 않게 먼저 한다

    try
    {
        Game game(GameContext::findDataFolder(argc > 0 ? argv[0] : ""));
        game.play();
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << std::endl << "오류로 게임을 끝냅니다: " << e.what() << std::endl;
    }
    catch (...)
    {
        std::cerr << std::endl << "알 수 없는 오류로 게임을 끝냅니다." << std::endl;
    }
    // 창이 바로 닫히지 않게 Enter를 기다린다
    std::cerr << "Enter를 누르면 창을 닫습니다.";
    std::string line;
    std::getline(std::cin, line);
    return 1;
}
