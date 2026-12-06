#pragma once

#include "Component.h"
#include "PropertyList.h"

class AudioClip;

// GameObject에 붙여서 소리를 재생하는 Component (Unity의 AudioSource와 같은 역할)
// - AudioClip(소리 데이터)을 소유하고, 재생/정지/루프/볼륨을 제어한다.
// - Component이므로 Scene이 GameObject를 지울 때 같이 지워지고,
//   소멸자에서 소리를 멈추기 때문에 Scene이 바뀌면 BGM도 자동으로 정리된다.
class AudioSource : public Component
{
public:
    // wavPath : 재생할 wav 파일 경로
    AudioSource(GameObject* ownerObject, const wchar_t* wavPath);
    ~AudioSource() override;

    void Update(float deltaTime) override;

    void Play();
    void Stop();
    bool IsPlaying() const;

    void SetLoop(bool loop) { m_Loop = loop; }
    bool GetLoop() const { return m_Loop; }

    // 0.0 ~ 1.0
    void SetVolume(float volume);
    float GetVolume() const { return m_Volume; }

    // true면 첫 Update에서 자동 재생 (Unity의 Play On Awake)
    void SetPlayOnStart(bool playOnStart) { m_PlayOnStart = playOnStart; }

    bool IsLoaded() const;
    
    void GetProperties(PropertyList& props) override;

	void OnValidate() override;

private:
    AudioClip* m_Clip;
    bool m_Loop;
    float m_Volume;
    bool m_PlayOnStart;
    bool m_Started;
};
