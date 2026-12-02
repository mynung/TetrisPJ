#pragma once
#include <string>
#include <vector>

// 글자 배치 계산 도구 (static 함수). 정렬은 바이트 수가 아니라 화면 열 수로 한다
class TextUtil
{
public:
    // 문자열이 화면에서 차지하는 열 수
    static int displayWidth(const std::string& s);

    // 1234567 → "1,234,567" (음수도 처리)
    static std::string formatNumber(long long value);

    // 12345 → "12,345원"
    static std::string won(long long amount);

    // 화면 열 수 기준으로 width열이 되게 공백을 채운다
    static std::string padLeft(const std::string& s, int width);
    static std::string padRight(const std::string& s, int width);

    // 남은 시간(ms) → "mm:ss" (올림)
    static std::string formatClock(int ms);

    // 지난 시간(ms) → "mm:ss" (버림)
    static std::string formatElapsed(int ms);

    // width열에 맞게 띄어쓰기 기준으로 줄을 나눈다
    static std::vector<std::string> wrap(const std::string& s, int width);
};
