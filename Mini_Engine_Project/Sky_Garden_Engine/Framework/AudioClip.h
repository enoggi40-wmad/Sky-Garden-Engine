#pragma once

#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

// wav 파일 1개를 읽어서 DirectSound 보조 버퍼(Secondary Buffer)에 담아두는 클래스
// Unity의 AudioClip처럼 "소리 데이터" 역할
// 재생 여부/루프/볼륨 같은 "어떻게 틀지"는 AudioSource가 결정한다.
class AudioClip
{
public:
    AudioClip();
    ~AudioClip();

    // PCM wav 파일 로드 (RIFF 청크를 순서대로 읽어서 fmt, data 청크를 찾음)
    bool LoadWav(const wchar_t* filePath);
    void Release();

    bool Play(bool loop);
    void Stop();
    bool IsPlaying() const;

    // volume : 0.0 (무음) ~ 1.0 (원래 크기)
    void SetVolume(float volume);

    bool IsLoaded() const { return m_Buffer != nullptr; }

    // 길이(초)
    float GetLength() const;

private:
    AudioClip(const AudioClip&) = delete;
    AudioClip& operator=(const AudioClip&) = delete;

    IDirectSoundBuffer8* m_Buffer;
    WAVEFORMATEX m_Format;
    DWORD m_DataSize;
};
