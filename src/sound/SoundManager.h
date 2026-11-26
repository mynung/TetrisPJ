#pragma once
#include <array>
#include <string>

// 효과음 종류. 파일 이름은 SoundManager.cpp의 표에 있다 (기획안 효과음 목록).
enum class Sfx
{
    Select,       // 메뉴 이동, Enter
    Lock,         // 박스 고정
    Clear,        // 줄 삭제(출고)
    Break,        // 파손주의 파손
    Bonus,        // 안전 적재, 냉동 묶음
    StageClear,   // 근무일 완료
    StageFail,    // 적재 실패, 시간 초과
    SpeedUp,      // 컨베이어 가속
    Supervisor,   // 반장 순찰 예고
    Tick,         // 남은 시간 10초 이하 매초
    Dialog,       // 대사 넘길 때
    Ending,       // 엔딩 제목 표시
    Count         // 개수 세기용 (소리 아님)
};

// 효과음 재생. 소리는 "있으면 좋은 것"이라, 파일이 없거나 소리 장치가 없어도 게임은 멈추지 않는다.
// 효과음 파일은 tools/make_sounds.py로 직접 합성해 만들었다 (저작권 걱정 없음).
// Windows에서는 PlaySound(winmm)로 WAV를 재생하고, macOS·Linux에서는 아무 소리도 내지 않는다.
// 장면들은 Sfx 이름만 알고, 파일 경로·재생 API는 이 클래스 안에만 있다.
class SoundManager
{
public:
    // folder 안의 WAV 파일을 쓴다. 생성할 때 어떤 파일이 있는지 한 번만 확인해 둔다.
    explicit SoundManager(std::string folder = "assets/sound/");

    // 재생 요청. 파일이 없으면 조용히 넘어간다. 이전 소리가 재생 중이면 새 소리로 바뀐다(PlaySound는 한 번에 하나)
    void play(Sfx sfx) const;

    // 설정 화면의 효과음 켜기·끄기. 끄면 재생 중인 소리도 멈춘다
    void setEnabled(bool enabled);
    bool isEnabled() const { return m_isEnabled; }

private:
    static constexpr std::size_t kCount = static_cast<std::size_t>(Sfx::Count);

    static const char* fileName(Sfx sfx);
    std::string pathOf(Sfx sfx) const;

    std::string m_folder;
    std::array<bool, kCount> m_isAvailable{};   // 파일이 실제로 있는 효과음만 true
    bool m_isEnabled = true;
};
