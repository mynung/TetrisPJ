#include "TextUtil.h"

#include "ScreenBuffer.h"   // glyphBytes·glyphWidth: 화면 버퍼와 같은 글자 폭 규칙을 쓰기 위해

int TextUtil::displayWidth(const std::string& s)
{
    int width = 0;
    std::size_t index = 0;
    while (index < s.length())
    {
        width += ScreenBuffer::glyphWidth(s, index);
        index += ScreenBuffer::glyphBytes(s, index);
    }
    return width;
}

std::string TextUtil::formatNumber(long long value)
{
    const bool isNegative = value < 0;
    const std::string digits = std::to_string(isNegative ? -value : value);

    // 앞에서부터 옮겨 적다가, 남은 자리 수가 3의 배수가 되는 곳마다 쉼표를 넣는다
    std::string result;
    for (std::size_t i = 0; i < digits.length(); ++i)
    {
        const std::size_t left = digits.length() - i;
        if (i > 0 && left % 3 == 0)
        {
            result += ',';
        }
        result += digits[i];
    }
    return isNegative ? "-" + result : result;
}

std::string TextUtil::won(long long amount)
{
    return formatNumber(amount) + "원";
}

std::string TextUtil::padLeft(const std::string& s, int width)
{
    const int gap = width - displayWidth(s);
    return gap > 0 ? std::string(gap, ' ') + s : s;
}

std::string TextUtil::padRight(const std::string& s, int width)
{
    const int gap = width - displayWidth(s);
    return gap > 0 ? s + std::string(gap, ' ') : s;
}

int TextUtil::centerX(const std::string& s, int left, int width)
{
    const int gap = width - displayWidth(s);
    return gap > 0 ? left + gap / 2 : left;
}

std::string TextUtil::formatClock(int ms)
{
    if (ms < 0)
    {
        ms = 0;
    }
    const int totalSeconds = (ms + 999) / 1000;   // 올림
    const int minutes = totalSeconds / 60;
    const int seconds = totalSeconds % 60;

    std::string result;
    result += static_cast<char>('0' + minutes / 10 % 10);
    result += static_cast<char>('0' + minutes % 10);
    result += ':';
    result += static_cast<char>('0' + seconds / 10);
    result += static_cast<char>('0' + seconds % 10);
    return result;
}

std::string TextUtil::formatElapsed(int ms)
{
    if (ms < 0)
    {
        ms = 0;
    }
    const int totalSeconds = ms / 1000;
    const int minutes = totalSeconds / 60;
    const int seconds = totalSeconds % 60;
    std::string result = (minutes < 10 ? "0" : "") + std::to_string(minutes) + ":";
    result += (seconds < 10 ? "0" : "") + std::to_string(seconds);
    return result;
}

std::vector<std::string> TextUtil::wrap(const std::string& s, int width)
{
    std::vector<std::string> lines;
    std::string line;
    std::string word;
    // 끝에 공백을 하나 붙여서, 마지막 단어도 반복 안에서 처리되게 한다
    const std::string text = s + " ";
    for (char c : text)
    {
        if (c != ' ')
        {
            word += c;
            continue;
        }
        if (word.empty())
        {
            continue;   // 공백이 여러 개
        }
        if (line.empty())
        {
            line = word;
        }
        else if (displayWidth(line + " " + word) <= width)
        {
            line += " " + word;
        }
        else
        {
            lines.push_back(line);
            line = word;
        }
        word.clear();
    }
    if (!line.empty())
    {
        lines.push_back(line);
    }
    return lines;
}
