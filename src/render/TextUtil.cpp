#include "TextUtil.h"

#include "ScreenBuffer.h"   // glyphBytes·glyphWidth: 화면 버퍼와 같은 글자 폭 규칙을 쓰기 위해

namespace text
{
    int displayWidth(std::string_view s)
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

    std::string formatNumber(long long value)
    {
        const bool negative = value < 0;
        std::string digits = std::to_string(negative ? -value : value);

        // 뒤에서부터 세 자리마다 쉼표를 넣는다
        std::string result;
        int count = 0;
        for (auto it = digits.rbegin(); it != digits.rend(); ++it)
        {
            if (count > 0 && count % 3 == 0)
            {
                result.insert(result.begin(), ',');
            }
            result.insert(result.begin(), *it);
            ++count;
        }
        if (negative)
        {
            result.insert(result.begin(), '-');
        }
        return result;
    }

    std::string padLeft(std::string_view s, int width)
    {
        const int gap = width - displayWidth(s);
        std::string result(gap > 0 ? static_cast<std::size_t>(gap) : 0, ' ');
        result += s;
        return result;
    }

    std::string padRight(std::string_view s, int width)
    {
        std::string result(s);
        const int gap = width - displayWidth(s);
        if (gap > 0)
        {
            result.append(static_cast<std::size_t>(gap), ' ');
        }
        return result;
    }

    int centerX(std::string_view s, int left, int width)
    {
        const int gap = width - displayWidth(s);
        return left + (gap > 0 ? gap / 2 : 0);
    }

    std::string formatClock(std::chrono::milliseconds time)
    {
        long long ms = time.count();
        if (ms < 0)
        {
            ms = 0;
        }
        const long long totalSeconds = (ms + 999) / 1000;   // 올림
        const long long minutes = totalSeconds / 60;
        const long long seconds = totalSeconds % 60;

        std::string result;
        result += static_cast<char>('0' + (minutes / 10) % 10);
        result += static_cast<char>('0' + minutes % 10);
        result += ':';
        result += static_cast<char>('0' + seconds / 10);
        result += static_cast<char>('0' + seconds % 10);
        return result;
    }
}
