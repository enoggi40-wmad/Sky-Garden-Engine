#include "AudioManager.h"

#pragma comment(lib, "dsound.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "dxguid.lib")

AudioManager& AudioManager::Get()
{
    static AudioManager instance;
    return instance;
}

AudioManager::~AudioManager()
{
    Shutdown();
}

bool AudioManager::Initialize(HWND hwnd)
{
    Shutdown();

    // 1. 기본 사운드 장치로 DirectSound 객체 생성
    if (FAILED(DirectSoundCreate8(nullptr, &m_DirectSound, nullptr)))
    {
        m_DirectSound = nullptr;
        return false;
    }

    // 2. 협력 수준 설정
    // DSSCL_PRIORITY : 주 버퍼의 포맷을 직접 바꿀 수 있는 수준
    if (FAILED(m_DirectSound->SetCooperativeLevel(hwnd, DSSCL_PRIORITY)))
    {
        Shutdown();
        return false;
    }

    // 3. 주 버퍼(Primary Buffer) 가져오기
    // 주 버퍼 = 사운드카드로 나가는 최종 믹싱 버퍼
    DSBUFFERDESC bufferDesc = {};
    bufferDesc.dwSize = sizeof(DSBUFFERDESC);
    bufferDesc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRLVOLUME;
    bufferDesc.dwBufferBytes = 0;      // 주 버퍼는 크기를 0으로 줘야 함
    bufferDesc.lpwfxFormat = nullptr;  // 주 버퍼는 포맷을 SetFormat으로 따로 지정

    if (FAILED(m_DirectSound->CreateSoundBuffer(&bufferDesc, &m_PrimaryBuffer, nullptr)))
    {
        Shutdown();
        return false;
    }

    // 4. 주 버퍼 포맷 지정 : 44.1kHz, 16bit, 스테레오 (CD 음질, 일반적인 wav 포맷)
    WAVEFORMATEX waveFormat = {};
    waveFormat.wFormatTag = WAVE_FORMAT_PCM;
    waveFormat.nSamplesPerSec = 44100;
    waveFormat.wBitsPerSample = 16;
    waveFormat.nChannels = 2;
    waveFormat.nBlockAlign = (waveFormat.wBitsPerSample / 8) * waveFormat.nChannels;
    waveFormat.nAvgBytesPerSec = waveFormat.nSamplesPerSec * waveFormat.nBlockAlign;
    waveFormat.cbSize = 0;

    if (FAILED(m_PrimaryBuffer->SetFormat(&waveFormat)))
    {
        Shutdown();
        return false;
    }

    return true;
}

void AudioManager::Shutdown()
{
    if (m_PrimaryBuffer)
    {
        m_PrimaryBuffer->Release();
        m_PrimaryBuffer = nullptr;
    }

    if (m_DirectSound)
    {
        m_DirectSound->Release();
        m_DirectSound = nullptr;
    }
}
