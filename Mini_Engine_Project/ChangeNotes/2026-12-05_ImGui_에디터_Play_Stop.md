# 2026-12-05 ImGui 에디터 (3) Play / Stop

## 한 줄 요약
Unity처럼 **Edit 모드**(씬 멈춤, 구경/편집)와 **Play 모드**(게임 실행)를 나눴다. 메뉴바 가운데 Play/Stop 버튼 하나로 전환하고, Stop하면 씬을 다시 로드해서 Play 전 상태로 되돌린다. 에디터는 Sakura 씬을 열어둔 채 시작하고, `Scene` 메뉴로 Title/Sakura를 바꿀 수 있다. 제출 빌드(`EDITOR_ENABLED = false`)는 그대로 Title부터, 항상 Update한다.

전체 10단계 중 5단계 완료.

| 단계 | 내용 | 상태 |
|---|---|---|
| 1~3 | ImGui, EditorUI, 도킹, RenderTexture, Game 창 | 완료 |
| 4 | 카메라 분리, Scene 창 | 완료 |
| 5 | Play / Stop | **완료** |
| 6 | Renderer 등록을 Scene::OnComponentAdded/Removed로 정리 | 다음 |
| 7 | Hierarchy 패널 | |
| 8 | Inspector 패널 | |
| 9 | Project 패널 (에셋 브라우저) | |
| 10 | 마무리 노트 | |

---

## 1. 원리: "씬 Update를 부를지 말지"가 전부다

게임이 움직이는 건 전부 `Update()` 안에서 일어난다.

| Update 안에서 일어나는 것 | 담당 |
|---|---|
| 캐릭터 이동, 중력, 바닥 처리 | PlayerController, CharacterController |
| 애니메이션 진행 | Animator |
| BGM 시작 | AudioSource (첫 Update에 재생) |
| Title에서 Enter로 씬 전환 | SceneManager::Update |

그래서 `m_PlayState` 하나로 `SceneManager::Update()`를 부를지 말지만 정하면 된다. 렌더링은 상태와 상관없이 매 프레임 하므로 Edit 모드에서도 화면은 계속 보인다.

```
GraphicsClass::Frame()
  1. EditorUI::Update()          F1, 게임 입력 차단 여부 결정
  2. IsPlaying()?
       yes -> SceneManager::Update()   게임 진행
       no  -> 건너뜀                    씬 멈춤
  3. Render()
       Game 창 / Scene 창 텍스처에 그리기
       EditorUI::Render()
         DrawPlayButton()  <- 클릭되면 Play() / Stop()
                              (다음 프레임 2번부터 반영)
```

| 함수 | 하는 일 |
|---|---|
| `Play()` | `m_PlayState = Play`, Game 창에 포커스 |
| `Stop()` | `m_PlayState = Edit`, `SceneManager::LoadScene(m_EditScene)`으로 초기화 |
| `OpenScene()` | Edit 모드일 때만 `m_EditScene` 기억 + 씬 로드 + 에디터 카메라 재정렬 |

---

## 2. Scene 뷰와 Game 뷰는 같은 월드를 본다

작업 중에 헷갈렸던 부분이다. "Unity에서 Start 씬으로 Play하면 Game 뷰는 Main으로 넘어가도 Scene 뷰는 Start에 남아 있지 않나?" 하고 생각했는데, **실제로는 Scene 뷰도 같이 Main으로 바뀐다.**

Unity도 로드된 월드는 하나뿐이고, Scene 뷰와 Game 뷰는 그 월드를 **카메라만 다르게** 보는 창이다. 우리 엔진도 4단계에서 같은 구조로 만들었다.

| | Play 전 | Play 중 Enter 후 | Stop 후 |
|---|---|---|---|
| Unity (Scene 뷰 / Game 뷰) | Start / Start | Main / Main | Start / Start |
| 우리 엔진 | Title / Title | Sakura / Sakura | Title / Title |

Scene 뷰만 Start에 남기려면 씬 두 개를 동시에 메모리에 올려야 한다. 메모리와 로딩이 두 배가 되고, 게임이 돌아가는 동안 화면에 안 나오는 씬을 편집하는 의미도 없어서 Unity도 그렇게 하지 않는다.

---

## 3. 클래스 구조와 관계

```
GraphicsClass
  --(합성)--> SceneManager
  --(합성)--> EditorUI
                ..(연관: 빌려 씀)..> SceneManager   LoadScene()만 호출
                PlayState m_PlayState
                SceneType m_EditScene
GraphicsClass ..(읽기)..> EditorUI::IsPlaying()  -> SceneManager::Update 여부 결정
```

| 클래스 | 변경 | 관계 |
|---|---|---|
| EditorUI | `PlayState`, `m_EditScene`, Play/Stop/OpenScene, Scene 메뉴, Play 버튼 | SceneManager를 빌려 씀 (연관) |
| SceneManager | `GetCurrentSceneType()` 읽기 함수 하나 | GraphicsClass가 소유 (그대로) |
| EditorCamera | `ResetAlignment()` 한 줄 | |
| GraphicsClass | EditorUI에 SceneManager 전달, Edit 모드면 Update 건너뜀 | |

---

## 4. 왜 이렇게 구현했나 (설계 이유)

1. **"Play 전에 열어둔 씬"을 EditorUI가 기억하는 이유**
   후보는 SceneManager, EditorUI, Scene 셋이었다. 제출 빌드에는 Play/Stop이라는 개념 자체가 없다. SceneManager에 넣으면 게임에 필요 없는 에디터 정보가 런타임에 섞이고, Scene은 Stop 때 지워지고 다시 만들어지니 스스로 기억할 수 없다. **에디터에만 있는 개념은 에디터가 들고 있는다.** 런타임 쪽은 `GetCurrentSceneType()` 읽기 함수 하나만 늘었다.

2. **SceneManager를 소유하지 않고 빌려 쓰는 이유 (연관)**
   SceneManager의 수명은 GraphicsClass가 책임진다. EditorUI는 포인터만 받아서 `LoadScene()`만 부른다. 7단계 Hierarchy도 이 포인터로 씬을 읽을 예정이라 지금 연결해뒀다.

3. **Play할 땐 로드하지 않고 Stop할 때만 로드하는 이유**
   Edit 모드에선 Update가 한 번도 돌지 않아서 씬이 이미 처음 상태다. Play를 누르면 로딩 없이 바로 시작된다.

4. **Stop = 다시 로드인 이유**
   씬이 `SakuraScene::Initialize()` 코드로 만들어지는 구조라, 지우고 다시 만드는 게 가장 확실한 복원이다. EditorCamera는 씬 밖(EditorUI)에 있어서 이때 지워지지 않고 위치가 유지된다. **4단계에서 EditorCamera를 GameObject로 만들지 않은 이유가 여기서 드러난다.**

5. **Edit 모드에서 Enter로 씬이 안 넘어가는 이유**
   Title의 Enter 처리가 `SceneManager::Update()` 안에 있어서 Update를 안 부르면 자연스럽게 막힌다. 따로 막는 코드가 필요 없다.

6. **씬 바꾸기를 두 겹으로 막은 이유**
   - UI: `ImGui::BeginMenu("Scene", !IsPlaying())`로 Play 중엔 메뉴를 회색으로. 사용자가 "지금은 못 한다"를 바로 안다.
   - 함수: `OpenScene()` 맨 앞에서 `IsPlaying()`이면 return. 나중에 Project 창 등 다른 곳에서 불러도 규칙이 한 곳에서 지켜진다.
   - 막는 건 "에디터가 씬을 바꾸는 것"뿐이다. Play 중 게임 코드가 `LoadScene()`을 직접 부르는 것(Title -> Sakura)은 게임의 일부라 허용한다. Stop하면 `m_EditScene`으로 돌아오니 꼬이지 않는다.

7. **게임 입력 = Play 중 + Game 창일 때만**
   마우스는 Game 화면 위에 있을 때, 키보드는 Game 창이 포커스일 때만 DirectInput을 연다. Unity처럼 Game 창을 눌러야 조작이 게임으로 간다. Play를 누르면 Game 창에 자동으로 포커스를 준다.

8. **에디터는 Sakura로 시작하는 이유**
   "어차피 Play하면 Title에서 Sakura로 넘어가니 Sakura를 강제로 띄울 필요가 없지 않나?"도 고민했다. 하지만 Edit 모드에선 Enter가 안 먹어서 Title을 열어두면 멈춘 상태의 Sakura를 볼 수 없다. 7, 8단계 Hierarchy/Inspector 작업은 Edit 모드에서 Sakura를 열어둔 상태로 하게 되므로 Sakura로 시작한다. 단, `SceneManager::Initialize()`는 건드리지 않고 `EditorUI::Initialize()`에서 `OpenScene(Sakura)`를 불러서 **제출 빌드는 그대로 Title부터** 시작한다.

9. **F1로 숨기면 자동 Play**
   게임 화면만 보는데 멈춰 있으면 이상하니까.

---

## 5. 변경 파일

| 파일 | 변경 |
|---|---|
| `SceneManager.h` | `GetCurrentSceneType()` |
| `EditorCamera.h` | `ResetAlignment()` |
| `EditorUI.h` | `PlayState` enum, `Initialize(..., SceneManager*)`, `IsPlaying()`, `Play/Stop/OpenScene/DrawPlayButton`, `m_SceneManager`, `m_PlayState`, `m_EditScene`, `m_GameViewFocused` |
| `EditorUI.cpp` | 시작 시 Sakura 열기, `Update()` 입력 규칙, `Scene` 메뉴, Play/Stop 버튼, Game 창 포커스 기록, 새 함수 4개 |
| `graphicsclass.cpp` | EditorUI 초기화에 `m_SceneManager` 전달, Edit 모드면 `SceneManager::Update()` 건너뜀 |

---

## 6. 시행착오 / 고민한 것

| 고민 | 결론 |
|---|---|
| Play 중 Scene 뷰는 시작 씬에 남아야 하나? | 아니다. Unity도 월드는 하나, Scene/Game 뷰는 카메라만 다른 창. Play 중 씬이 바뀌면 둘 다 바뀐다 (2장) |
| Sakura를 강제로 띄울 필요가 있나? | Edit 모드에선 Update가 멈춰 Enter가 안 먹으므로 편집하려면 필요. 에디터에서만 Sakura로 시작 |
| Play / 정지 / 초기화 버튼이 따로 있나? | 버튼은 하나. Stop이 정지 + 초기화를 같이 한다 (Unity와 같음). Pause/Step은 필요하면 나중에 추가 가능 |
| Play를 누르면 에디터가 꺼지나? | 아니다. 바뀌는 건 씬 Update, 게임 입력, Scene 메뉴 활성 여부뿐. Scene 창, 에디터 카메라, 도킹은 그대로 |
| 4단계 때 사고 재발 방지 | 4단계에서 "어디부터 어디까지 교체" 지시가 애매해 `ImGui_ImplDX11_Init` 줄이 지워진 적이 있다. 이번엔 교체 범위를 코드로 정확히 표시했고, 적용도 파일에 직접 해서 기존 줄이 빠지지 않았는지 확인했다 |

---

## 7. 확인 방법
1. 시작하면 Sakura 씬이 Edit 상태 (캐릭터 정지, BGM 없음, 애니메이션 정지)
2. 메뉴바 가운데 초록 **Play** -> 빨간 **Stop**, BGM/조작/애니메이션 시작 (Game 창 클릭 후 WASD)
3. 캐릭터를 옮긴 뒤 **Stop** -> 처음 위치로. Scene 창 카메라 위치는 그대로
4. `Scene > Title` 후 Play -> Enter로 Sakura -> Stop하면 Title로
5. Play 중 `Scene` 메뉴는 회색
6. Play 중 다른 창 클릭 후 WASD -> 캐릭터 안 움직임
7. F1 -> 자동 Play, 게임 화면만
8. `EDITOR_ENABLED = false` 빌드는 Title부터, 항상 Update

---

## 8. 알려진 한계
- **씬 직렬화가 없다.** 씬을 코드로 만들기 때문에 Stop하면 코드에 적힌 처음 상태로 돌아간다. 그래서 8단계 Inspector가 생기면 **Edit 모드에서 바꾼 값도 Stop하면 사라진다.** Unity는 씬을 파일로 저장해서 이 문제가 없다. 다음 과제: 씬 직렬화 (씬 -> 파일 저장/로드).
- 시작할 때 `SceneManager::Initialize()`가 Title을 한 번 만들고 바로 Sakura로 바꾼다. Title은 가벼워서 체감은 없다.
- Edit 모드에서 캐릭터는 첫 Update 전 포즈(T포즈 등)로 보일 수 있다.

---

## 9. 다음 단계 (6단계: Renderer 등록 정리)
지금 Renderer만 `Scene::AddGameObject()` 안에서 `GetComponent<Renderer>()`로 따로 등록한다. Light, Collider처럼 `OnComponentAdded/Removed`에서 등록/해제하도록 통일하고 `RendererManager::RemoveRenderer()`를 추가한다. 에디터에서 오브젝트/컴포넌트를 삭제할 때 지워진 Renderer를 그리다 크래시 나는 것을 막기 위해 Hierarchy보다 먼저 한다.
