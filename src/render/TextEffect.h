#pragma once
#include <chrono>
#include <string>
#include <string_view>

// 타자기 효과: 글자를 한 자씩 정해진 간격으로 보여준다 (대사 창).
// 한글은 여러 바이트로 된 글자라, 바이트 단위로 자르면 반 글자가 찍혀 깨진다.
// ScreenBuffer와 같은 글자 경계 규칙으로 한 글자씩 넘기므로 어떤 인코딩으로 빌드해도 깨지지 않는다.
class TextEffect
{
public:
    static constexpr std::chrono::milliseconds kDefaultInterval{30};   // 기획안: 30ms에 한 글자

    explicit TextEffect(std::chrono::milliseconds interval = kDefaultInterval);

    void start(std::string_view text);           // 새 문장을 처음부터
    void update(std::chrono::milliseconds dt);   // 지난 시간만큼 글자를 더 보여준다
    void finish();                               // 남은 글자를 한 번에 보여준다 (Enter)

    bool isFinished() const;
    std::string_view visibleText() const;        // 지금까지 보이는 부분

private:
    std::string m_text;
    std::size_t m_visibleBytes = 0;
    std::chrono::milliseconds m_interval;
    std::chrono::milliseconds m_elapsed{0};
};
