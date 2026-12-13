#pragma once

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

// DirectSound 장치(IDirectSound8)와 주 버퍼(Primary Buffer)를 관리하는 클래스
// DirectInputClass와 같은 싱글톤 패턴을 사용한다.
// - 장치는 프로그램 전체에서 1개만 있으면 되기 때문
// - SystemClass에서 Initialize / Shutdown만 호출하면 되므로 기존 구조를 거의 건드리지 않음
// 실제 소리 데이터(보조 버퍼)는 AudioClip이, 재생 제어는 AudioSource(Component)가 담당한다.
class AudioManager
{
public:

    static AudioManager& Get();

    // hwnd : DirectSound 협력 수준(Cooperative Level) 설정에 필요한 윈도우 핸들
    bool Initialize(HWND hwnd);
    void Shutdown();

    IDirectSound8* GetDevice() const { return m_DirectSound; }
    bool IsInitialized() const { return m_DirectSound != nullptr; }

private:
    AudioManager() = default;
    ~AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    IDirectSound8* m_DirectSound = nullptr;
    IDirectSoundBuffer* m_PrimaryBuffer = nullptr;
};
