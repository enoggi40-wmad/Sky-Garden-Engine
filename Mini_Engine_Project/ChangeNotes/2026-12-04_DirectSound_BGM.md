# 2026-12-04 DirectSound 루프 BGM (과제 3.3)

## 한 줄 요약
DirectSound로 wav BGM을 무한 반복 재생한다. 새 클래스 3개(AudioManager, AudioClip, AudioSource)를 추가했고, 기존 코드는 SystemClass 2곳과 SakuraScene 1곳에만 몇 줄 넣었다.

---

## 1. 원리: DirectSound는 어떻게 소리를 내나

| 개념 | 설명 |
|---|---|
| IDirectSound8 (장치) | 사운드카드를 대표하는 객체. 프로그램에 1개만 있으면 된다. |
| Primary Buffer (주 버퍼) | 사운드카드로 나가는 최종 믹싱 버퍼. 여러 소리가 여기서 섞인다. 포맷(44.1kHz/16bit/스테레오)만 지정한다. |
| Secondary Buffer (보조 버퍼) | 소리 하나(wav 하나)의 PCM 데이터를 담는 버퍼. 각각 재생/정지/볼륨/루프를 따로 제어할 수 있다. |
| Cooperative Level | 다른 프로그램과 사운드카드를 어떻게 나눠 쓸지. DSSCL_PRIORITY = 주 버퍼 포맷 변경 가능. |
| DSBPLAY_LOOPING | 보조 버퍼 끝에 도달하면 처음으로 돌아가서 계속 재생. **루프 BGM의 핵심 플래그.** |

재생 흐름:
```
wav 파일 -> (RIFF 청크 파싱) -> PCM 데이터 -> 보조 버퍼 Lock / 복사 / Unlock
-> Play(DSBPLAY_LOOPING) -> 주 버퍼에서 믹싱 -> 스피커
```

---

## 2. 클래스 구조와 관계

```
SystemClass ......(호출)......> AudioManager (싱글톤, IDirectSound8 + 주 버퍼)
                                      ^
                                      | (장치 사용 : 연관)
SakuraScene
  -> GameObject "BGM"  --(합성)--> AudioSource : Component  --(합성)--> AudioClip (보조 버퍼)
```

| 클래스 | 역할 | 관계 |
|---|---|---|
| **AudioManager** (신규) | DirectSound 장치와 주 버퍼 생성/해제 | 싱글톤. SystemClass가 Initialize/Shutdown만 호출 |
| **AudioClip** (신규) | wav 1개를 읽어 보조 버퍼에 담음. Play/Stop/SetVolume | AudioManager의 장치를 사용(연관). AudioSource가 소유(합성) |
| **AudioSource** (신규) | GameObject에 붙는 Component. 루프/볼륨/자동재생 설정 | Component 상속. AudioClip을 소유(합성) |

Unity와 비교:
- Unity의 **AudioClip** = 소리 데이터, **AudioSource** = 그걸 트는 Component, **AudioListener/AudioSettings** = 장치. 같은 역할 분리로 만들었다.

---

## 3. 왜 이렇게 구현했나 (설계 이유)

1. **AudioManager를 싱글톤으로 한 이유**
   사운드 장치는 프로그램 전체에서 1개면 충분하다. 이미 엔진의 `DirectInputClass`가 같은 싱글톤 패턴(`Get()`)을 쓰고 있어서 같은 방식으로 맞췄다. 덕분에 SystemClass에 멤버 변수를 추가하지 않고 `Initialize`와 `Shutdown` 호출만 넣으면 됐다. **기존 구조를 최소로 건드리는 것**이 목표였다.

2. **장치 / 데이터 / 재생을 3개로 나눈 이유**
   하나의 SoundClass에 다 넣으면(rastertek 튜토리얼 방식) wav가 하나 늘 때마다 클래스를 고치거나 새로 만들어야 한다. 나누면 효과음이 추가돼도 `AddComponent<AudioSource>(경로)` 한 줄이면 된다. 엔진을 과제용이 아니라 범용으로 만든다는 원칙과 같다.

3. **AudioSource를 Component로 만든 이유**
   Scene이 바뀌면 `SceneManager::LoadScene`이 이전 Scene을 delete한다. 이때 GameObject, Component가 같이 지워지고 AudioSource 소멸자에서 소리를 멈춘다. 그래서 **Scene 전환 시 BGM 정리 코드를 따로 안 써도 된다.** (Title로 돌아가는 기능이 생겨도 자동으로 멈춤)

4. **생성자가 아니라 첫 Update에서 재생하는 이유 (PlayOnStart)**
   SakuraScene::Initialize에서는 FBX와 텍스처를 로딩하느라 시간이 걸린다. 생성자에서 바로 틀면 로딩하는 동안 노래가 먼저 흘러가 버린다. 첫 Update는 Scene이 실제로 화면에 나오기 시작하는 시점이라 이때 튼다. (Unity의 Play On Awake와 같은 개념)

5. **wav 헤더를 44바이트로 고정해서 읽지 않은 이유**
   wav는 RIFF 청크 구조라서, 변환 프로그램에 따라 `LIST` 같은 추가 청크가 `fmt `과 `data` 사이에 들어갈 수 있다. 고정 44바이트로 읽으면 그런 파일에서 잡음이 나거나 실패한다. 그래서 청크를 순서대로 읽으면서 `fmt `과 `data`를 찾고, 모르는 청크는 건너뛰게 했다.

6. **볼륨을 0~1로 받아서 데시벨로 바꾼 이유**
   DirectSound 볼륨 단위는 1/100 dB(-10000 ~ 0)다. 사람이 쓰기엔 0~1이 직관적이고, 귀는 소리 크기를 로그로 느끼기 때문에 `2000 * log10(volume)`으로 변환했다. (20*log10 = dB, 단위가 1/100이라 x100)

7. **초기화 실패 시 게임을 끄지 않는 이유**
   사운드 장치가 없거나 wav가 없을 때 `return false`를 하면 프로그램이 아예 안 켜진다. 소리는 부가 기능이라 로그(OutputDebugString)만 남기고 계속 실행되게 했다.

8. **해제 순서**
   보조 버퍼는 장치보다 먼저 해제되어야 한다. `SystemClass::Shutdown`에서 Graphics(SceneManager -> Scene -> AudioSource) 해제 **다음에** `AudioManager::Shutdown`을 호출했다.

9. **라이브러리 링크를 `#pragma comment`로 한 이유**
   `DirectInputClass.cpp`가 `dinput8.lib`를 이미 같은 방식으로 링크하고 있다. 프로젝트 속성(추가 종속성)을 안 건드려도 되고, 사운드 코드를 빼면 링크도 같이 빠진다.

10. **DSBCAPS_GLOBALFOCUS**
    창이 포커스를 잃어도(다른 창 클릭) BGM이 끊기지 않도록 했다.

---

## 4. 시행착오

| 문제 | 원인 | 해결 |
|---|---|---|
| 음원이 mp3 | DirectSound 보조 버퍼는 압축 안 된 PCM만 담을 수 있다. mp3를 풀려면 디코더가 따로 필요 | ffmpeg로 PCM 16bit 스테레오 wav로 변환 |
| 44.1kHz wav가 약 32MB | 무압축이라 큼. 파일 전송 한도(25MB)를 넘어서 엔진 폴더로 옮길 수 없었음 | **32kHz** 스테레오 16bit로 변환해 23.5MB. 3분 4초 곡. 주 버퍼가 44.1kHz여도 DirectSound가 자동으로 리샘플링해서 섞어준다 |
| wav 끝에 알 수 없는 청크가 붙음 | 파일 전송 과정에서 C2PA(출처 메타데이터) 청크가 파일 끝에 추가됨 | 소리 데이터는 원본과 바이트 단위로 동일함을 확인. 청크 파서가 `data` 청크까지만 읽으므로 영향 없음 (설계 이유 5가 실제로 도움이 된 경우) |

---

## 5. 변경 파일

### 신규
| 파일 | 내용 |
|---|---|
| `AudioManager.h / .cpp` | DirectSoundCreate8, SetCooperativeLevel(DSSCL_PRIORITY), 주 버퍼 생성 + SetFormat(44100, 16bit, 2ch), Shutdown |
| `AudioClip.h / .cpp` | LoadWav(RIFF 청크 파싱 -> 보조 버퍼 생성 -> Lock/복사/Unlock), Play(loop), Stop, IsPlaying, SetVolume(0~1 -> dB), GetLength |
| `AudioSource.h / .cpp` | Component. SetLoop, SetVolume, SetPlayOnStart, Play, Stop. 소멸자에서 Stop + AudioClip delete |
| `data/Sakura/Sakura_BGM.wav` | zephiramusic-autumn-lofi를 변환 (PCM 16bit, 32kHz, 스테레오, 3분 4초) |

### 수정 (기존 코드는 지우거나 바꾸지 않고 추가만)
**systemclass.cpp** (3곳)
```cpp
#include "AudioManager.h"      // DirectSound BGM (과제 3.3)

// Initialize() : DirectInput 초기화 바로 다음
if (!AudioManager::Get().Initialize(m_hwnd))
{
    OutputDebugStringA("[Audio] DirectSound initialize failed. Running without sound.\n");
}

// Shutdown() : m_Graphics 해제 바로 다음
AudioManager::Get().Shutdown();
```

**SakuraScene.cpp** (2곳)
```cpp
#include "AudioSource.h"

// Initialize() 맨 끝
GameObject* bgmObject = new GameObject("BGM");
AudioSource* bgm = bgmObject->AddComponent<AudioSource>(L"./data/Sakura/Sakura_BGM.wav");
bgm->SetLoop(true);          // 끝나면 처음부터 반복
bgm->SetVolume(0.6f);        // 0.0 ~ 1.0
bgm->SetPlayOnStart(true);   // 첫 Update에서 자동 재생
AddGameObject(bgmObject);
```

**Framework.vcxproj / .filters**: 신규 6개 파일 등록 (소스 파일 / 헤더 파일 필터)

---

## 6. 조절 값
| 값 | 위치 | 기본 |
|---|---|---|
| 볼륨 | SakuraScene `bgm->SetVolume` | 0.6 |
| 루프 | SakuraScene `bgm->SetLoop` | true |
| 주 버퍼 포맷 | AudioManager::Initialize | 44100Hz / 16bit / 2ch |

---

## 7. 면접 대비 한 줄 답변
- **DirectSound 루프는 어떻게?** 보조 버퍼에 wav PCM 전체를 올리고 `Play(0, 0, DSBPLAY_LOOPING)`으로 재생한다. 버퍼 끝에서 하드웨어/믹서가 자동으로 처음으로 돌아간다.
- **주 버퍼와 보조 버퍼 차이?** 주 버퍼는 최종 출력용 1개, 보조 버퍼는 소리마다 1개씩이다. 보조 버퍼들이 주 버퍼에서 섞인다.
- **클래스 관계?** AudioSource는 Component를 상속하고 AudioClip을 합성으로 소유한다. AudioClip은 AudioManager의 장치를 사용하는 연관 관계다. AudioManager는 싱글톤.
- **왜 Component?** Scene 수명에 소리 수명을 묶기 위해서. Scene이 지워지면 자동으로 멈춘다.

## 8. 다음에 할 수 있는 것 (지금은 안 함)
- 긴 음악을 통째로 메모리에 올리지 않고 조금씩 채우는 **스트리밍 버퍼** (현재는 23MB를 한 번에 로드)
- 같은 wav를 여러 AudioSource가 공유하도록 ResourceManager에 AudioClip 캐시 (`DuplicateSoundBuffer`)
- 3D 사운드 (IDirectSound3DBuffer, 거리 감쇠)
- 볼륨 키 조절, 일시정지
