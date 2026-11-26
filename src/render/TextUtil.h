#pragma once
#include <string>
#include <vector>

// 화면에 글자를 배치할 때 쓰는 계산 도구 모음 (객체를 만들지 않고 쓰는 static 멤버 함수들).
// 한글·■ 같은 글자는 화면 2열, ASCII는 1열을 차지하므로(ScreenBuffer와 같은 규칙)
// 정렬·가운데 맞춤은 바이트 수가 아니라 "화면 열 수"로 계산해야 한다.
class TextUtil
{
public:
    // 문자열이 화면에서 차지하는 열 수
    static int displayWidth(const std::string& s);

    // 1234567 → "1,234,567" (음수도 처리)
    static std::string formatNumber(long long value);

    // 화면 열 수 기준으로 width열이 되도록 왼쪽(padLeft) 또는 오른쪽(padRight)에 공백을 채운다.
    static std::string padLeft(const std::string& s, int width);
    static std::string padRight(const std::string& s, int width);

    // left부터 width열 범위의 가운데에 s를 놓을 때의 시작 x
    static int centerX(const std::string& s, int left, int width);

    // 남은 시간(ms) → "mm:ss". 1초 미만이 남아도 0이 되기 전까지는 올려서 보여준다 (400ms → "00:01")
    static std::string formatClock(int ms);

    // 지난 시간(ms) → "mm:ss" (버림: 1.9초 → "00:01")
    static std::string formatElapsed(int ms);

    // 화면 width열에 맞게 띄어쓰기 기준으로 줄을 나눈다. 한 단어가 width보다 길면 그 단어만 한 줄
    static std::vector<std::string> wrap(const std::string& s, int width);
};
