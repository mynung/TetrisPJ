#include "TruckArt.h"

// 아스키 아트는 ASCII 글자만 쓴다 → 어떤 인코딩·터미널에서도 한 글자 = 화면 1열이라 모양이 틀어지지 않는다.
// 역슬래시(\\)는 C++ 문자열 안에서 두 번 써야 한 글자가 된다.
const std::vector<std::string>& TruckArt::forDay(int day)
{
    // 1일차 · 첫 출근: 9번 도크의 1톤 트럭 (밤)
    static const std::vector<std::string> kDay1 = {
        ".          *            [ DOCK 9 ]           *         .",
        "             _________________________",
        "            |                         |\\_______",
        "            |   GREENJOA LOGISTICS    | |  __  \\",
        "            |          1 TON          | | |  |  \\",
        "            |_________________________|_|_|__|___\\",
        "                 (@)            (@)          (@)",
        "==========================================================",
    };
    // 2일차 · 적응기: 냉동 탑차
    static const std::vector<std::string> kDay2 = {
        "      *        *     C O L D   C H A I N     *        *",
        "   ___________________________________________",
        "  |  *                                     *  |\\_________",
        "  |      GREENJOA   FRESH  &  FROZEN          |  ____    \\",
        "  |      [ -18 C ]   [####]   [####]          | |    |    \\",
        "  |___________________________________________|_|____|_____\\",
        "       (@)  (@)                    (@)  (@)          (@)",
        "==============================================================",
    };
    // 3일차 · 추석 대목: 박스가 넘치는 짐칸과 보름달
    static const std::vector<std::string> kDay3 = {
        "                                                     .--.",
        "  [##][##][##][##][##][##][##][##]                  (    )",
        "  [##][##][##][##][##][##][##][##][##]               '--'",
        " _[##][##][##][##][##][##][##][##][##]_",
        "|   CHUSEOK  SPECIAL     GREENJOA       |\\_________",
        "|   [##][##][##][##][##][##][##][##]    |  ____    \\",
        "|_______________________________________|_|____|_____\\",
        "     (@)  (@)                  (@)               (@)",
        "==========================================================",
    };
    // 4일차 · 마지막 트럭: 새벽 4시 57분, 5시에 떠나는 대형 트레일러 (해 뜨기 전이라 별)
    static const std::vector<std::string> kDay4 = {
        "  04:57 AM              *                  .              *",
        "        .                        *                .",
        " _________________________________________________",
        "|                                                 |\\__________",
        "|   GREENJOA LOGISTICS        LAST TRUCK  05:00   |  _____    \\",
        "|                                                 | |     |    \\",
        "|_________________________________________________|_|_____|_____\\",
        "    (@)(@)                          (@)(@)              (@)",
        "==================================================================",
    };
    // 엔딩: 해 뜨는 길로 떠나는 트럭
    static const std::vector<std::string> kEnding = {
        "                          \\    |    /",
        "                      '.   .-'''''-.   .'",
        "                  -- -- (    SUN    ) -- --",
        "      ___________________'-._____.-'___________________",
        "                   ____________________",
        "     >>>          |  GREENJOA          |\\_____",
        "       >>>        |    THANK  YOU      | |  _ \\",
        "     >>>          |____________________|_|_|_|_\\",
        "                       (@)          (@)      (@)",
        "==========================================================",
    };

    switch (day)
    {
    case 1:
        return kDay1;
    case 2:
        return kDay2;
    case 3:
        return kDay3;
    case 4:
        return kDay4;
    default:
        return kEnding;
    }
}

Color TruckArt::colorForDay(int day)
{
    switch (day)
    {
    case 1:
        return Color::Gray;       // 밤
    case 2:
        return Color::SkyBlue;    // 냉동
    case 3:
        return Color::Yellow;     // 보름달, 대목
    case 4:
        return Color::White;      // 새벽
    default:
        return Color::Yellow;     // 해돋이
    }
}

int TruckArt::widthOf(const std::vector<std::string>& art)
{
    int width = 0;
    for (const std::string& line : art)
    {
        const int length = static_cast<int>(line.length());   // ASCII라 글자 수 = 화면 열 수
        if (length > width)
        {
            width = length;
        }
    }
    return width;
}
