#pragma once
#include <array>
#include <string>

#include "../common/GameTypes.h"   // Sfx

// 효과음 재생. 소리는 없어도 되는 기능이라, 파일이나 소리 장치가 없어도 게임은 멈추지 않는다.
// 효과음 파일(assets/sound/*.wav)은 tools/make_sounds.py로 직접 합성해 만들었다.
// Windows에서는 PlaySound(winmm)로 WAV를 재생하고, macOS·Linux에서는 아무 소리도 내지 않는다.
// 장면들은 Sfx 이름만 알고, 파일 경로·재생 함수는 이 클래스 안에만 있다.
class SoundManager
{
public:
    // folder 안의 WAV 파일을 쓴다 (끝에 '/' 포함). 생성할 때 어떤 파일이 있는지 한 번만 확인해 둔다.
    explicit SoundManager(const std::string& folder = "assets/sound/");

    // 재생 요청. 파일이 없으면 아무것도 하지 않는다.
    // PlaySound는 한 번에 소리 하나만 낸다: 짧은 소리(메뉴·고정·대사)는 나는 중인 소리에 양보하고,
    // 나머지는 이전 소리를 끊고 난다.
    void play(Sfx sfx) const;

    // 설정 화면의 효과음 켜기·끄기. 끄면 재생 중인 소리도 멈춘다
    void setEnabled(bool enabled);
    bool isEnabled() const { return m_isEnabled; }

private:
    static constexpr std::size_t kCount = static_cast<std::size_t>(Sfx::Count);

    static const char* fileName(Sfx sfx);   // Sfx → "lock.wav" (switch)
    std::string pathOf(Sfx sfx) const;

    std::string m_folder;
    std::array<bool, kCount> m_isAvailable{};   // [12주] 효과음 종류 수만큼. 파일이 실제로 있는 효과음만 true
    bool m_isEnabled = true;
};
