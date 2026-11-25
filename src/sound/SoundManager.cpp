#include "SoundManager.h"

#include <fstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <mmsystem.h>   // PlaySoundA
#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")   // PlaySound가 들어 있는 라이브러리. 프로젝트 설정 대신 코드에서 링크한다
#endif
#endif

SoundManager::SoundManager(std::string folder)
    : m_folder(std::move(folder))
{
    for (std::size_t i = 0; i < kCount; ++i)
    {
        const std::ifstream file(pathOf(static_cast<Sfx>(i)), std::ios::binary);
        m_isAvailable[i] = file.good();
    }
}

void SoundManager::play(Sfx sfx) const
{
    const auto index = static_cast<std::size_t>(sfx);
    if (!m_isEnabled || index >= kCount || !m_isAvailable[index])
    {
        return;
    }
#ifdef _WIN32
    // SND_ASYNC: 소리가 끝날 때까지 기다리지 않는다 (게임이 멈추지 않게)
    // SND_NODEFAULT: 파일을 못 읽으면 윈도우 기본 "띵" 소리 대신 조용히 넘어간다
    PlaySoundA(pathOf(sfx).c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
#endif
}

void SoundManager::setEnabled(bool enabled)
{
    m_isEnabled = enabled;
#ifdef _WIN32
    if (!enabled)
    {
        PlaySoundA(nullptr, nullptr, 0);   // 재생 중인 소리를 멈춘다
    }
#endif
}

const char* SoundManager::fileName(Sfx sfx)
{
    switch (sfx)
    {
    case Sfx::Select:
        return "select.wav";
    case Sfx::Lock:
        return "lock.wav";
    case Sfx::Clear:
        return "clear.wav";
    case Sfx::Break:
        return "break.wav";
    case Sfx::Bonus:
        return "bonus.wav";
    case Sfx::StageClear:
        return "stage_clear.wav";
    case Sfx::StageFail:
        return "stage_fail.wav";
    case Sfx::SpeedUp:
        return "speedup.wav";
    case Sfx::Supervisor:
        return "supervisor.wav";
    case Sfx::Tick:
        return "tick.wav";
    case Sfx::Dialog:
        return "dialog.wav";
    case Sfx::Ending:
        return "ending.wav";
    case Sfx::Count:
        break;
    }
    return "";
}

std::string SoundManager::pathOf(Sfx sfx) const
{
    return m_folder + fileName(sfx);
}
