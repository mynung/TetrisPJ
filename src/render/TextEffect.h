#pragma once
#include <string>

// 타자기 효과: 글자를 한 자씩 보여 준다 (한글이 반 글자로 깨지지 않게 글자 단위로)
class TextEffect
{
public:
    static constexpr int kDefaultIntervalMs = 30;   // 30ms에 한 글자

    explicit TextEffect(int intervalMs = kDefaultIntervalMs);

    void start(const std::string& text);
    void update(int dtMs);
    void finish();                         // 남은 글자를 한 번에 (Enter)

    bool isFinished() const;
    std::string visibleText() const;

private:
    std::string m_text;
    std::size_t m_visibleBytes = 0;
    int m_intervalMs;
    int m_elapsedMs = 0;
};
