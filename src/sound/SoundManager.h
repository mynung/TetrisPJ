#pragma once
#include <array>
#include <string>

#include "../common/GameTypes.h"

// 효과음 재생 (Windows만). 파일이 없어도 게임은 그대로 돈다
class SoundManager
{
public:
    // folder 안의 WAV 파일을 쓴다 (끝에 '/' 포함)
    explicit SoundManager(const std::string& folder = "assets/sound/");

    // 재생. 짧은 소리는 나는 중인 소리에 양보한다
    void play(Sfx sfx) const;

    // 효과음 켜기, 끄기 (끄면 재생 중인 소리도 멈춘다)
    void setEnabled(bool enabled);
    bool isEnabled() const { return m_isEnabled; }

private:
    static constexpr std::size_t kCount = static_cast<std::size_t>(Sfx::Count);

    static const char* fileName(Sfx sfx);
    std::string pathOf(Sfx sfx) const;

    std::string m_folder;
    std::array<bool, kCount> m_isAvailable{};   // [12주] 파일이 있는 효과음만 true
    bool m_isEnabled = true;
};
