# 2026-12-06 ImGui 에디터 (6) Inspector + PropertyList + 컴포넌트 팩토리

## 한 줄 요약
Unity처럼 **Inspector 창**을 만들었다. 선택한 오브젝트의 이름, Transform, 컴포넌트 값을 보고 고칠 수 있고, **Add Component / Remove Component**, Hierarchy에서 오브젝트를 끌어다 **Transform 칸에 넣기**까지 된다.

이번 단계의 핵심은 기능보다 **"사용자 컴포넌트를 새로 만들어도 엔진 파일을 한 줄도 안 고치게"** 만드는 구조였다. 처음 만든 구조를 두 번 갈아엎었고, 최종 구조(PropertyList)는 내가 Unity의 `[SerializeField]`를 예로 들어 직접 제안한 방식이다.

전체 11단계 중 8단계 완료.

| 단계 | 내용 | 상태 |
|---|---|---|
| 1~4 | ImGui, Game/Scene 창, EditorCamera | 완료 |
| 5 | Play / Stop | 완료 |
| 6 | Renderer 등록 정리 | 완료 |
| 7 | Hierarchy | 완료 |
| 8 | Inspector (Transform, 값 자동 표시, Add/Remove, 팩토리) | **완료** |
| 9 | Project 창 + 에셋 칸 (나머지 컴포넌트 Add Component 등록) | 다음 |
| 10 | 씬 직렬화 (JSON, PropertyList 재사용, 오브젝트 ID) | |
| 11 | 마무리 노트 | |

8단계는 너무 커서 나눠서 했다.

| 작은 단계 | 내용 |
|---|---|
| 8-1 | 이름 + Transform 편집 |
| 8-2 | 컴포넌트 값 편집 (처음 버전: 손으로 짠 dynamic_cast 목록) |
| 8-3 | 컴포넌트 팩토리 + Add / Remove Component |
| 8-4 | PropertyList로 교체 (8-4-1 틀, 8-4-2 사용자 컴포넌트, 8-4-3 엔진 컴포넌트, 8-4-4 Inspector 자동화) |
| 정리 | Hierarchy 드래그 선택 버그, SakuraScene 카메라 버그 |

---

## 1. 8-1 이름 + Transform

### Transform을 그대로 그리면 안 되는 이유
회전은 내부에서 **쿼터니언**으로 저장된다. Inspector에 Euler 각도(X, Y, Z)로 보여주려면 매 프레임 쿼터니언을 Euler로 바꿔야 하는데, 같은 회전도 Euler로는 여러 표현이 있어서(예: (180, 0, 180) = (0, 180, 0)) **숫자가 튄다.** 드래그하던 X값이 갑자기 다른 숫자로 바뀌는 식이다.

**해결: Euler 캐시**
- 사용자가 입력한 Euler 값을 EditorUI가 기억해 둔다 (`m_EulerCache`)
- 그 값으로 쿼터니언을 만들어 Transform에 넣는다
- 대상 오브젝트가 바뀌었거나, **다른 코드가 회전을 바꿨을 때만**(`m_EulerSourceRotation`과 비교) 쿼터니언에서 다시 읽는다

Unity도 Inspector에 보이는 회전 값은 따로 저장해 둔 "사람이 입력한 Euler"다.

### 자기 Transform은 왜 PropertyList에 안 넣나
- 우리 엔진에서 Transform은 컴포넌트 목록에 있는 게 아니라 `gameObject->transform` **멤버**다. 그래서 `GetComponents()` 반복에 안 나온다.
- 위 Euler 캐시 같은 전용 처리가 필요하다.

Unity도 Transform은 항상 맨 위에 고정된 전용 그리기를 쓴다.

---

## 2. 8-2 처음 버전: 에디터가 컴포넌트를 하나하나 안다

```cpp
// ComponentInspector.cpp (처음 버전)
#include "Floater.h"
#include "Rotator.h"
#include "Orbiter.h"
...
if (Floater* f = dynamic_cast<Floater*>(component)) { DrawFloater(f); return; }
if (Rotator* r = dynamic_cast<Rotator*>(component)) { DrawRotator(r); return; }
...
```

**잘한 점**: 컴포넌트가 ImGui를 모른다. 런타임 코드(컴포넌트)가 에디터 코드(ImGui)에 의존하지 않는 방향은 맞았다. Unity의 `CustomEditor`처럼 그리는 코드를 에디터 쪽에 모은 것이다.

**문제**: 새 컴포넌트를 만들 때마다 **엔진의 ComponentInspector.cpp를 고쳐야 한다.**

---

## 3. 8-3 컴포넌트 팩토리 (Add Component)

### 문제: C++은 "Floater"라는 글자로 Floater를 만들 수 없다
Add Component 메뉴에서 "Floater"를 고르면 `new Floater(...)`를 해야 하는데, C++은 **실행 중에 클래스 이름으로 객체를 만드는 기능(리플렉션)**이 없다.

| | C# (Unity) | C++ (우리 엔진) |
|---|---|---|
| 리플렉션 | 있음. 이름으로 타입 찾기, 변수 목록 읽기 가능 | 없음. RTTI(`typeid`, `dynamic_cast`)만 있음 |
| Add Component 목록 | 엔진이 알아서 모든 MonoBehaviour를 찾음 | **누군가 "이름 -> 만드는 함수"를 적어줘야 함** |
| Inspector 칸 | `[SerializeField]`를 리플렉션으로 읽음 | **누군가 "띄울 변수 목록"을 알려줘야 함** |

Unreal은 C++인데도 `UCLASS()`, `UPROPERTY()` 매크로를 붙이고, 빌드 전에 **Unreal Header Tool**이 헤더를 읽어서 리플렉션 코드를 자동으로 만들어 준다. 우리는 그런 도구를 만들기엔 과해서, 매크로로 직접 등록하는 방식을 골랐다. 결과적으로 **Unity의 사용법 + Unreal식 등록 매크로**를 섞은 구조가 됐다.

### 표를 누가 채우나 (A vs B)
- **A**: 에디터(또는 팩토리 .cpp)에 모든 컴포넌트를 적어둔다 -> 새 컴포넌트마다 엔진 파일 수정
- **B**: 각 컴포넌트가 **자기 .cpp에서 스스로 등록**한다 -> 엔진 파일 수정 없음

처음엔 "새 컴포넌트를 만들 때 에디터 파일을 고쳐야 하니까 A 아닌가?"라고 생각했는데, 반대였다. A가 바로 "에디터 파일을 고쳐야 하는" 방식이고, B를 골랐다.

```cpp
// Floater.cpp 맨 아래 (사용자 파일)
REGISTER_COMPONENT(Floater);
```

```cpp
// ComponentFactory.h
#define REGISTER_COMPONENT(Type)                                        \
    static ComponentRegistrar s_ComponentRegistrar_##Type(#Type,        \
        [](GameObject* gameObject) -> Component*                       \
        {                                                               \
            return gameObject->AddComponent<Type>();                    \
        })
```

- `#Type` : 이름을 글자로 (`"Floater"`)
- 전역 static 객체(`ComponentRegistrar`)의 생성자는 **main() 전에** 실행된다 -> 프로그램이 켜질 때 표가 다 채워져 있다

### 함정: 전역 static끼리의 생성 순서 (static initialization order fiasco)
표(`std::map`)를 그냥 전역 static으로 두면, `Floater.cpp`의 등록 객체가 **표보다 먼저** 만들어질 수 있다. C++은 다른 .cpp 파일끼리 전역 변수 생성 순서를 보장하지 않는다. 그러면 아직 없는 map에 넣다가 터진다.

**해결**: 표를 **함수 안 static**으로 둔다. 함수 안 static은 "처음 불릴 때" 만들어지므로, 누가 먼저 부르든 그 순간 만들어진다.
```cpp
std::map<std::string, CreateFunc>& ComponentFactory::GetTable()
{
    static std::map<std::string, CreateFunc> table;
    return table;
}
```

### 등록 조건: 생성자가 GameObject 하나로 만들어져야 함
팩토리는 `AddComponent<Type>()`처럼 **인자 없이** 만든다. 그래서 나머지 인자에는 기본값이 필요하다.
- Floater, Rotator, Orbiter : 기본값 추가 (Orbiter의 `center = nullptr`는 `Update()`의 `if (!m_Center) return;` 덕분에 안전)
- 기존 SakuraScene처럼 인자를 다 넣는 코드는 그대로 동작한다. 기본값은 **생략했을 때만** 쓰인다.

### Remove Component
- `GameObject::RemoveComponent()` : Scene에 먼저 알리고(`OnComponentRemoved`, Renderer/Light/Collider 목록에서 빼기) delete
- 활성 카메라를 지우면 `m_ActiveCamera`도 비운다
- Inspector가 컴포넌트 목록을 **도는 도중에** 지우면 반복자가 깨지므로, 7단계 Delete와 같이 **예약했다가 그리기가 끝난 뒤** 지운다 (`m_PendingRemoveComponent`)

---

## 4. 시행착오: Inspector 구조를 두 번 갈아엎음

### 시도 1: 사용자 컴포넌트 그리기도 ComponentInspector에 추가
Orbiter를 Inspector에 띄우려고 ComponentInspector.cpp에 `DrawOrbiter()`를 추가하려 했다.

> 나: "Orbiter는 사용자 컴포넌트인데 엔진 내부를 건드리게 되잖아"

맞는 지적이었다. 팩토리를 B(자기 등록)로 만든 이유와 똑같은 문제가 Inspector에 그대로 남아 있었다.

### 시도 2: REGISTER_INSPECTOR (사용자 Editor 파일에서 그리기 함수 등록)
팩토리처럼 "그리기 함수"도 사용자 쪽 `Editor/OrbiterInspector.cpp`에서 등록하게 했다. 엔진 파일은 안 고쳐도 된다.

> 나: "이건 Inspector를 위한 하드 코딩이잖아"

이것도 맞다. 리플렉션이 없으면 "이 컴포넌트는 이 칸을 그린다"를 **누군가는 손으로 적어야 하고**, 위치만 엔진에서 사용자 파일로 옮겼을 뿐이다. 컴포넌트를 하나 만들면 파일이 2개(컴포넌트 + Editor)가 되고, ImGui 코드를 사용자가 직접 짜야 한다.

### 최종: 내가 제안한 구조 - Unity [SerializeField] 방식
> 나: "유니티의 [SerializeField] 방식처럼 Inspector에 뭘 띄울 건지 사용자가 정할 수 있게 만들어야지"

핵심 아이디어: 컴포넌트가 **ImGui 코드가 아니라 "내 변수 목록"만 데이터로** 알려준다. 그리는 건 엔진이 한 번만 짠다.

```cpp
// Orbiter.cpp (사용자) : ImGui 모름, 그냥 "띄울 변수"만 적음
void Orbiter::GetProperties(PropertyList& props)
{
    props.Object("Center", &m_Center);
    props.Float("Radius", &m_Radius, 0.5f, 0.0f, 10000.0f);
    props.Float("Speed", &m_Speed, 0.05f);
}

REGISTER_COMPONENT(Orbiter);
```

```
Component (엔진)
  virtual void GetProperties(PropertyList&)   Inspector에 띄울 변수   = [SerializeField]
  virtual void OnValidate()                   Inspector에서 값이 바뀜 = Unity OnValidate

ComponentInspector (엔진, 한 번만)
  목록을 돌면서 타입별로 자동으로 그림
    Float  -> DragFloat      Int    -> SliderInt / DragInt
    Bool   -> Checkbox       Float3 -> DragFloat3
    Color  -> ColorEdit3     Object -> Hierarchy에서 끌어다 놓는 칸

씬 저장 (10단계, 한 번만)
  같은 목록을 돌면서 JSON에 쓰고 읽음
```

| | 시도 1 | 시도 2 | 최종 (PropertyList) |
|---|---|---|---|
| 새 컴포넌트에 엔진 수정 | 필요 | 불필요 | 불필요 |
| 사용자가 ImGui 코드 작성 | X | 필요 | **불필요** |
| 파일 수 | 1 | 2 (컴포넌트 + Editor) | 1 |
| 10단계 저장에 재사용 | X | X | **같은 목록으로 자동** |

`GetProperties()`에 안 적은 변수(Floater의 `m_Time`, `m_StartY` 등)는 Inspector에 안 뜬다. Unity에서 `[SerializeField]`를 안 붙인 private 변수와 같다.

### PropertyList 설계
```cpp
struct Property
{
    std::string name;
    PropertyType type;   // Float, Int, Bool, Float3, Color, Object
    void* value;         // 컴포넌트 멤버 변수의 주소
    float speed, min, max;
};
```
- **변수 주소(`void*`) + 타입(enum)**만 들고 있다. Inspector는 타입을 보고 알맞은 포인터로 바꿔서(`(float*)p.value`) 그 주소에 직접 쓴다.
- 이름 + 타입 + 주소는 리플렉션이 주는 정보와 같다. 매크로로 멤버 오프셋을 자동으로 뽑는 "미니 리플렉션"도 생각했지만, 복잡도에 비해 얻는 게 적어서 안 넣었다. 대신 **가상 함수 하나로 사람이 목록을 적는** 방식을 골랐다.
- `Component.h`에는 `#include`가 아니라 `class PropertyList;` 선언만 둔다. 참조로만 받으니 크기를 몰라도 되고, 모든 컴포넌트가 `<vector>`, `<string>`을 끌고 다니지 않는다.
- 기본 구현을 빈 함수 `{}`로 둔 이유: 순수 가상(`= 0`)이면 **모든** 컴포넌트가 강제로 구현해야 한다. 띄울 값이 없는 컴포넌트는 안 적으면 된다.

### OnValidate는 언제 필요한가
Inspector는 Setter를 거치지 않고 **변수에 직접 쓴다.** 그래서 Setter가 하던 일이 빠질 수 있다. 기준은 **"Setter가 대입 말고 뭔가 더 하는가?"**

| 컴포넌트 | Setter가 하는 일 | OnValidate |
|---|---|---|
| SpotLight | Inner는 **Outer보다** 작게 (기준이 다른 변수) | 필요. 고정 min/max로 표현 못 함 |
| AudioSource | 볼륨을 **소리 버퍼에도** 넣음 | 필요. `SetVolume()` 다시 호출 |
| PointLight | Range를 0 이상으로 | 불필요. PropertyList의 min 0 + AlwaysClamp가 대신함. LightManager가 매 프레임 값을 새로 읽음 |

### override 키워드
`GetProperties` 선언에 `override`를 붙인다. 이름을 틀려도(`GetProperty`) override가 없으면 **새 함수로 인식돼서 에러 없이 빌드되고**, Inspector에 아무것도 안 떠서 원인을 찾기 어렵다. override가 있으면 "재정의할 함수가 없다"고 컴파일러가 바로 알려준다. .h 선언에만 쓰고 .cpp 정의에는 쓰지 않는다.

---

## 5. "모든 컴포넌트가 Add Component에 떠야 하지 않아?"

맞는 목표다. 다만 팩토리는 GameObject 하나만 넘기므로, 생성자에 다른 것이 꼭 필요한 컴포넌트는 빈 채로 못 만든다. 생성자를 다 확인해서 3종류로 나눴다.

| 종류 | 컴포넌트 | 처리 |
|---|---|---|
| ① owner만 필요 | Floater, Rotator, Orbiter, Point/Spot/DirectionalLight, CameraComponent, FreeCameraController, InputController, PlayerController | 8단계에서 등록 |
| ② Scene에 있는 것 필요 | CharacterController (`Physics*`) | Scene에서 직접 찾게 바꾸고 등록 |
| ③ 에셋 필요 | ModelRenderer, SkinnedModelRenderer, BillboardRenderer, SkyBoxRenderer, UIRenderer, MeshCollider, AudioSource, Animator | **9단계**. Unity처럼 빈 채로 만들고 `Mesh: None` 같은 에셋 칸에 Project 창에서 끌어다 넣기 |

### ② CharacterController : Physics를 Scene에서 가져오기
```
전: Scene이 생성자로 Physics를 넘겨줌    AddComponent<CharacterController>(GetPhysics())
후: 안 넘겨주면 자기가 찾아감            gameObject -> GetScene() -> GetPhysics()
```
- `GameObject::GetScene()` 추가, 생성자 `physics = nullptr` 기본값, `FindPhysics()` 추가
- **생성자에서 한 번만 찾지 않는 이유**: SakuraScene은 컴포넌트를 다 붙인 **다음에** `AddGameObject()`를 한다. 생성자 시점엔 `m_Scene`이 아직 nullptr이다. 쓸 때 찾으면 순서와 상관없다.
- 시행착오: 적용할 때 `ApplyGravity`, `ProbeGround`에 예전 `if (!m_Physics) return;`이 남아 있었다. SakuraScene의 Player는 Physics를 직접 넘겨서 정상으로 보였지만, **Add Component로 붙인 CharacterController는 중력이 아예 안 됐을** 것이다. 파일 리뷰에서 찾아서 지웠다.

---

## 6. 컴포넌트를 떼도 안 터지게: "포인터를 들고 있지 말고 쓸 때 찾아라"

> 나: "PlayerController도 떼도 오류 안 나야지"

확인해 보니 PlayerController는 이미 안전했다.
- 아무도 PlayerController 포인터를 들고 있지 않다
- PlayerController도 Animator, CharacterController를 **매 프레임 `GetComponent`로 새로** 찾고, 없으면 넘어간다
- SkinnedModelRenderer도 Animator를 같은 방식으로 찾는다 (Animator를 떼면 T포즈)

**대신 SakuraScene 카메라가 위험했다.** `m_MainCamera`, `m_CutsceneCamera`, `m_PlayerCamera`를 멤버로 들고 있어서, 에디터에서 카메라를 지운 뒤 1, 2, 3 키를 누르면 지워진 주소로 `SetActiveCamera()`를 불러서 터진다. 8-3의 `OnComponentRemoved`는 Scene의 `m_ActiveCamera`만 비우고, 자식 클래스 SakuraScene의 멤버까지는 모른다.

**해결 (Unity `GameObject.Find`와 같은 방식)**
```cpp
CameraComponent* SakuraScene::FindCamera(const char* objectName) const
{
    for (GameObject* object : GetGameObjects())
    {
        if (object->GetName() == objectName)
            return object->GetComponent<CameraComponent>();
    }

    return nullptr;
}
```
키를 누를 때마다 이름으로 찾는다. 지워졌으면 nullptr이라 아무 일도 안 생긴다. 근본 해결(오브젝트 ID로 기억하기)은 10단계에서 한다.

---

## 7. Object 칸: Hierarchy에서 끌어다 놓기

> 나: "Transform도 Properties에 넣으면 되지 않아? 지금 Center가 안 들어가서 안 움직이는데 Unity는 그렇게 하잖아"

그게 `PropertyType::Object`다. Unity에서 `public Transform center;`를 쓰면 칸이 생기고 Hierarchy에서 끌어다 넣는 것과 같다.

ImGui 드래그 앤 드롭은 **이름표 문자열**로 주고받는다.
- 보내는 쪽 (7단계 Hierarchy, 이미 있음): `SetDragDropPayload("GAMEOBJECT", &gameObject, ...)`
- 받는 쪽 1 (7단계): Hierarchy 노드에 놓으면 부모 바꾸기
- 받는 쪽 2 (8단계): Inspector Object 칸에 놓으면 `*target = &dropped->transform`

이름표만 맞으면 어느 창끼리든 주고받을 수 있어서 Hierarchy 코드는 안 고쳤다. 자기 자신은 넣을 수 없게 막았다.

### 시행착오: 끌려고 누르는 순간 Inspector가 바뀜
> 나: "Hierarchy에서 드래그하려 하면 그 물체의 Inspector가 떠서 물리적으로 불가능한데?"

Hierarchy가 **마우스를 누르는 순간** 선택하고 있었다. Sakura_Tree를 끌려고 누르면 Inspector가 Sakura_Tree로 바뀌어서 Orbiter 칸이 사라진다.

**해결: "뗄 때, 안 끌었으면" 선택**
1. 누를 때: 어떤 노드를 눌렀는지만 기억 (`m_PressedNode`). 화살표(펼치기) 클릭은 이때 걸러냄
2. 뗄 때: 누른 노드 위에서 떼고, `GetMouseDragDelta()`가 0이면(안 끌었으면) 선택

`m_PressedNode`가 없으면 A를 B 위에 놓을 때(부모 바꾸기) B가 선택되는 문제가 생긴다.

---

## 8. 리뷰에서 뺀 것들
| 항목 | 왜 뺐나 |
|---|---|
| CameraComponent `Is Active` 칸 | `m_IsActive`에 직접 쓰면 Scene의 `m_ActiveCamera`는 그대로라서 화면은 안 바뀌고 두 카메라가 동시에 Active가 된다. 전환은 `SetActiveCamera()`를 거쳐야 함. 표시만 (`Active: Yes/No`) |
| FreeCameraController `Pitch`, `Yaw` 칸 | 실행 중 내부 상태. 바꿔도 우클릭 드래그 전엔 변화가 없다가 드래그하는 순간 튄다. 회전은 Transform 칸에서 이미 바꿀 수 있음. 대신 `const` 지역 변수였던 이동 속도, 마우스 감도를 멤버로 올려서 띄움 |
| Animator 등록 | 모델(`SkinnedModelClass*`) 없이는 못 만듦. 9단계 에셋 칸 때 |

---

## 9. 그 밖에 알게 된 것
- **Transparent 체크해도 반투명이 안 되는 이유**: Transparent는 "그리는 순서(투명 목록)"만 바꾼다. 실제로 비쳐 보이려면 Material에 불투명도(Opacity) 값과 셰이더 수정이 필요하다. 나중 작업으로 미룸.
- **Collider Layer**: 0~31 그룹 번호. Raycast에 레이어 마스크(비트)를 줘서 특정 그룹만 맞게 할 수 있다. 지금은 전부 0(Default)만 쓴다. Unity의 Layer와 같은 개념.
- **Stop 후 몇 초 멈춤**: 버그가 아니라 씬을 통째로 다시 만드는 시간(모델 로딩 포함)이 메인 스레드에서 걸리는 것. 캐싱으로 줄이는 건 나중 작업.

---

## 10. 클래스 관계 (교수님 설명용)
| 관계 | 예 | 의미 |
|---|---|---|
| 상속 | Component <- Floater, Light <- PointLight, Collider <- MeshCollider | 자식이 `GetProperties()`, `OnValidate()`를 재정의 (다형성). PointLight는 `Light::GetProperties()`를 먼저 부르고 자기 것 추가 |
| 합성 | PropertyList 가 Property 목록을 소유 | 목록이 사라지면 Property도 사라짐 |
| 합성 | Scene 이 Physics 를 소유 | Scene이 만들고 지움 |
| 연관 | CharacterController -> Physics | 빌려 쓰기만 함. 생성자로 받던 것을 "필요할 때 Scene을 통해 찾기"로 바꿈 |
| 연관 | Orbiter -> Transform (m_Center) | 다른 오브젝트의 Transform을 가리킴. 소유하지 않음 |
| 의존 | Component ..> PropertyList | 함수 인자로만 씀. 그래서 헤더에 전방 선언만 |
| 의존 | ComponentInspector ..> PropertyList, Component | 목록을 받아서 그리기만 함 |

**의존 방향**: 컴포넌트(런타임)는 ImGui(에디터)를 모른다. 에디터가 컴포넌트를 안다. 그래서 에디터를 빼고 게임만 빌드해도 컴포넌트 코드는 그대로 동작한다.

---

## 11. 바뀐 파일
| 파일 | 변경 |
|---|---|
| PropertyList.h (새 파일) | Property, PropertyType, PropertyList |
| ComponentFactory.h/.cpp (새 파일) | 이름 -> 생성 함수 표, `REGISTER_COMPONENT` |
| ComponentInspector.h/.cpp (새 파일) | GetProperties 목록 자동 그리기 + 엔진 컴포넌트 추가 UI. 사용자 컴포넌트 include 없음 |
| Component.h | `virtual GetProperties()`, `virtual OnValidate()` |
| GameObject.h/.cpp | `SetName`, `GetComponents`, `RemoveComponent`, `GetScene` |
| Scene.h/.cpp | `OnComponentRemoved`에서 활성 카메라 비우기, `SetRendererTransparent` |
| EditorUI.h/.cpp | Inspector 창, Euler 캐시, Add/Remove Component, Hierarchy 선택을 "뗄 때"로 |
| Floater, Rotator, Orbiter | 기본값, `GetProperties`, 등록 |
| Light.h, PointLight, SpotLight, DirectionalLight | `GetProperties` (+ SpotLight `OnValidate`), 등록 |
| Collider.h, AudioSource, Animator | `GetProperties` (+ AudioSource `OnValidate`) |
| CameraComponent, FreeCameraController, InputController, PlayerController | 등록 (+ 속도 값 `GetProperties`) |
| CharacterController | `FindPhysics()`, 등록, 값 `GetProperties` |
| SakuraScene.h/.cpp | 카메라 멤버 3개 삭제, `FindCamera()`로 이름 검색 |

## 남은 것
- VS 필터: `ComponentFactory`를 `Editor`에서 엔진 쪽 필터로 옮기기 (10단계 씬 불러오기에서도 쓰는 런타임 기능이라서)
- 9단계: Project 창 + 에셋 칸 + ③ 컴포넌트 등록
- 10단계: PropertyList로 씬 저장/불러오기, 오브젝트 ID
