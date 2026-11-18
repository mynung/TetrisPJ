#pragma once
#include <chrono>
#include <string>
#include <string_view>

// 화면에 글자를 배치할 때 쓰는 계산 도구 모음.
// 한글·■ 같은 글자는 화면 2열, ASCII는 1열을 차지하므로(ScreenBuffer와 같은 규칙)
// 정렬·가운데 맞춤은 바이트 수가 아니라 "화면 열 수"로 계산해야 한다.
namespace text
{
    // 문자열이 화면에서 차지하는 열 수
    int displayWidth(std::string_view s);

    // 1234567 → "1,234,567" (음수도 처리)
    std::string formatNumber(long long value);

    // 화면 열 수 기준으로 width열이 되도록 왼쪽(padLeft) 또는 오른쪽(padRight)에 공백을 채운다.
    // 이미 width열 이상이면 그대로 돌려준다.
    std::string padLeft(std::string_view s, int width);
    std::string padRight(std::string_view s, int width);

    // left부터 width열 범위의 가운데에 s를 놓을 때의 시작 x
    int centerX(std::string_view s, int left, int width);

    // 남은 시간 → "mm:ss". 1초 미만이 남아도 0초가 되기 전까지는 올려서 보여준다 (0:00.4 → "00:01")
    std::string formatClock(std::chrono::milliseconds time);
}
