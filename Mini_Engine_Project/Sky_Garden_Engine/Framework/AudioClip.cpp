#include "AudioClip.h"
#include "AudioManager.h"

#include <cstdio>
#include <cmath>

namespace
{
    // RIFF 청크 헤더 : 4글자 ID + 데이터 크기
    struct ChunkHeader
    {
        char id[4];
        DWORD size;
    };

    bool IsChunk(const ChunkHeader& chunk, const char* name)
    {
        return chunk.id[0] == name[0] && chunk.id[1] == name[1] &&
               chunk.id[2] == name[2] && chunk.id[3] == name[3];
    }
}

AudioClip::AudioClip()
    : m_Buffer(nullptr), m_Format(), m_DataSize(0)
{
}

AudioClip::~AudioClip()
{
    Release();
}

bool AudioClip::LoadWav(const wchar_t* filePath)
{
    Release();

    IDirectSound8* device = AudioManager::Get().GetDevice();
    if (!device)
    {
        return false;
    }

    FILE* file = nullptr;
    if (_wfopen_s(&file, filePath, L"rb") != 0 || !file)
    {
        return false;
    }

    // 1. RIFF 헤더 확인 : "RIFF" (크기) "WAVE"
    ChunkHeader riff = {};
    char waveId[4] = {};
    if (fread(&riff, sizeof(riff), 1, file) != 1 ||
        fread(waveId, 4, 1, file) != 1 ||
        !IsChunk(riff, "RIFF") ||
        waveId[0] != 'W' || waveId[1] != 'A' || waveId[2] != 'V' || waveId[3] != 'E')
    {
        fclose(file);
        return false;
    }

    // 2. 청크를 순서대로 읽으며 "fmt " 와 "data" 를 찾는다.
    // 헤더를 44바이트로 고정해서 읽지 않는 이유:
    // 변환 프로그램에 따라 LIST 같은 추가 청크가 중간에 들어가는 경우가 있기 때문
    bool foundFormat = false;
    bool foundData = false;
    ChunkHeader chunk = {};

    while (!foundData && fread(&chunk, sizeof(chunk), 1, file) == 1)
    {
        if (IsChunk(chunk, "fmt "))
        {
            // PCM 포맷 정보(16바이트)만 읽고 나머지는 건너뜀
            PCMWAVEFORMAT pcm = {};
            if (chunk.size < sizeof(PCMWAVEFORMAT) ||
                fread(&pcm, sizeof(PCMWAVEFORMAT), 1, file) != 1)
            {
                break;
            }

            m_Format = {};
            m_Format.wFormatTag = pcm.wf.wFormatTag;
            m_Format.nChannels = pcm.wf.nChannels;
            m_Format.nSamplesPerSec = pcm.wf.nSamplesPerSec;
            m_Format.nAvgBytesPerSec = pcm.wf.nAvgBytesPerSec;
            m_Format.nBlockAlign = pcm.wf.nBlockAlign;
            m_Format.wBitsPerSample = pcm.wBitsPerSample;
            m_Format.cbSize = 0;

            long remain = (long)(chunk.size - sizeof(PCMWAVEFORMAT)) + (long)(chunk.size & 1);
            fseek(file, remain, SEEK_CUR);
            foundFormat = true;
        }
        else if (IsChunk(chunk, "data"))
        {
            m_DataSize = chunk.size;
            foundData = true;  // 파일 포인터가 실제 소리 데이터 시작 위치에 있음
        }
        else
        {
            // 모르는 청크는 건너뜀 (청크 크기가 홀수면 1바이트 패딩이 붙음)
            fseek(file, (long)(chunk.size + (chunk.size & 1)), SEEK_CUR);
        }
    }

    // DirectSound 보조 버퍼는 압축되지 않은 PCM만 바로 담을 수 있음
    if (!foundFormat || !foundData || m_DataSize == 0 ||
        m_Format.wFormatTag != WAVE_FORMAT_PCM)
    {
        fclose(file);
        m_DataSize = 0;
        return false;
    }

    // 3. 보조 버퍼 생성
    // DSBCAPS_CTRLVOLUME : 볼륨 조절 가능
    // DSBCAPS_GLOBALFOCUS : 창이 포커스를 잃어도 소리가 계속 나도록
    DSBUFFERDESC bufferDesc = {};
    bufferDesc.dwSize = sizeof(DSBUFFERDESC);
    bufferDesc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_GLOBALFOCUS;
    bufferDesc.dwBufferBytes = m_DataSize;
    bufferDesc.lpwfxFormat = &m_Format;

    IDirectSoundBuffer* tempBuffer = nullptr;
    if (FAILED(device->CreateSoundBuffer(&bufferDesc, &tempBuffer, nullptr)))
    {
        fclose(file);
        m_DataSize = 0;
        return false;
    }

    // IDirectSoundBuffer -> IDirectSoundBuffer8 인터페이스로 변환
    HRESULT result = tempBuffer->QueryInterface(IID_IDirectSoundBuffer8, (void**)&m_Buffer);
    tempBuffer->Release();
    if (FAILED(result))
    {
        m_Buffer = nullptr;
        fclose(file);
        m_DataSize = 0;
        return false;
    }

    // 4. 버퍼를 잠그고(Lock) 파일의 소리 데이터를 바로 복사한 뒤 잠금 해제(Unlock)
    void* bufferPtr = nullptr;
    DWORD bufferSize = 0;
    if (FAILED(m_Buffer->Lock(0, m_DataSize, &bufferPtr, &bufferSize, nullptr, nullptr, 0)))
    {
        fclose(file);
        Release();
        return false;
    }

    size_t readCount = fread(bufferPtr, 1, bufferSize, file);
    m_Buffer->Unlock(bufferPtr, bufferSize, nullptr, 0);
    fclose(file);

    if (readCount != bufferSize)
    {
        Release();
        return false;
    }

    m_Buffer->SetCurrentPosition(0);
    return true;
}

void AudioClip::Release()
{
    if (m_Buffer)
    {
        m_Buffer->Stop();
        m_Buffer->Release();
        m_Buffer = nullptr;
    }
    m_DataSize = 0;
}

bool AudioClip::Play(bool loop)
{
    if (!m_Buffer)
    {
        return false;
    }

    // DSBPLAY_LOOPING : 버퍼 끝에 도달하면 처음으로 돌아가 계속 재생
    DWORD flags = loop ? DSBPLAY_LOOPING : 0;
    return SUCCEEDED(m_Buffer->Play(0, 0, flags));
}

void AudioClip::Stop()
{
    if (m_Buffer)
    {
        m_Buffer->Stop();
        m_Buffer->SetCurrentPosition(0);
    }
}

bool AudioClip::IsPlaying() const
{
    if (!m_Buffer)
    {
        return false;
    }

    DWORD status = 0;
    m_Buffer->GetStatus(&status);
    return (status & DSBSTATUS_PLAYING) != 0;
}

void AudioClip::SetVolume(float volume)
{
    if (!m_Buffer)
    {
        return;
    }

    // DirectSound 볼륨 단위는 1/100 dB (DSBVOLUME_MIN = -10000 ~ DSBVOLUME_MAX = 0)
    // 사람 귀는 소리 크기를 로그로 느끼므로 0~1 값을 데시벨로 변환한다.
    // dB = 20 * log10(volume) 이고, 단위가 1/100 dB 이므로 2000 * log10(volume)
    LONG dsVolume = DSBVOLUME_MIN;
    if (volume >= 1.0f)
    {
        dsVolume = DSBVOLUME_MAX;
    }
    else if (volume > 0.0001f)
    {
        dsVolume = (LONG)(2000.0f * log10f(volume));
        if (dsVolume < DSBVOLUME_MIN)
        {
            dsVolume = DSBVOLUME_MIN;
        }
    }

    m_Buffer->SetVolume(dsVolume);
}

float AudioClip::GetLength() const
{
    if (m_Format.nAvgBytesPerSec == 0)
    {
        return 0.0f;
    }
    return (float)m_DataSize / (float)m_Format.nAvgBytesPerSec;
}
