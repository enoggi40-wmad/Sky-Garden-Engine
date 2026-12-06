#include "AudioSource.h"
#include "AudioClip.h"

#include <windows.h>

AudioSource::AudioSource(GameObject* ownerObject, const wchar_t* wavPath)
    : Component(ownerObject),
    m_Clip(new AudioClip),
    m_Loop(false),
    m_Volume(1.0f),
    m_PlayOnStart(false),
    m_Started(false)
{
    // 로드에 실패해도 게임은 계속 실행되도록 로그만 남긴다.
    // (사운드 장치가 없는 PC에서도 프로그램이 꺼지지 않게)
    if (!m_Clip->LoadWav(wavPath))
    {
        OutputDebugStringA("[AudioSource] wav load failed: ");
        OutputDebugStringW(wavPath);
        OutputDebugStringA("\n");
    }
}

AudioSource::~AudioSource()
{
    if (m_Clip)
    {
        m_Clip->Stop();
        delete m_Clip;
        m_Clip = nullptr;
    }
}

void AudioSource::Update(float deltaTime)
{
    // 생성자가 아니라 첫 Update에서 재생하는 이유:
    // Scene Initialize(모델/텍스처 로딩) 도중에 틀면 로딩 시간만큼 소리가 먼저 흘러가버림
    // 첫 Update = Scene이 실제로 화면에 나오기 시작하는 시점
    if (m_PlayOnStart && !m_Started)
    {
        m_Started = true;
        Play();
    }
}

void AudioSource::Play()
{
    if (!m_Clip)
    {
        return;
    }

    m_Clip->SetVolume(m_Volume);
    m_Clip->Play(m_Loop);
}

void AudioSource::Stop()
{
    if (m_Clip)
    {
        m_Clip->Stop();
    }
}

bool AudioSource::IsPlaying() const
{
    return m_Clip && m_Clip->IsPlaying();
}

void AudioSource::SetVolume(float volume)
{
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;

    m_Volume = volume;

    if (m_Clip)
    {
        m_Clip->SetVolume(m_Volume);
    }
}

bool AudioSource::IsLoaded() const
{
    return m_Clip && m_Clip->IsLoaded();
}

void AudioSource::GetProperties(PropertyList& props)
{
    props.Float("Volume", &m_Volume, 0.01f, 0.0f, 1.0f);
    props.Bool("Loop", &m_Loop);
    props.Bool("Play On Start", &m_PlayOnStart);
}

void AudioSource::OnValidate()
{
    // 볼륨은 소리 버퍼에도 넣어야 해서 Setter를 다시 부름
    SetVolume(m_Volume);
}