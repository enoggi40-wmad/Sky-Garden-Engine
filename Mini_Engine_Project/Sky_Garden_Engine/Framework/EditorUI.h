#pragma once

#include <windows.h>

#include "EditorCamera.h"
#include "SceneManager.h"   // SceneType
#include <string>

#include <DirectXMath.h>

struct ID3D11Device;
struct ID3D11DeviceContext;
class RenderTexture;
class GameObject;
class Scene;
class Component;

// 에디터 상태: Edit = 씬 멈춤 (구경, 편집) / Play = 게임 실행
enum class PlayState
{
    Edit,
    Play
};

// =====================================================
// EditorUI
// 에디터 화면(ImGui)을 담당하는 클래스
// - Game 창, Scene 창용 RenderTexture와 EditorCamera를 소유
// - 런타임(Scene, Component)은 EditorUI를 모른다
// =====================================================
class EditorUI
{
public:
    EditorUI();
    ~EditorUI();

    bool Initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* deviceContext,
        int gameWidth, int gameHeight, SceneManager* sceneManager);
    void Shutdown();

    void Update();
    void Render();

    bool IsVisible() const { return m_Visible; }
    void SetVisible(bool visible);

    // GraphicsClass가 빌려 쓰는 것들
    RenderTexture* GetGameViewTexture() const { return m_GameView; }
    RenderTexture* GetSceneViewTexture() const { return m_SceneView; }
    EditorCamera* GetEditorCamera() { return &m_EditorCamera; }

    // 탭 뒤에 숨어 있으면 false (지난 프레임 기준) -> 안 그려서 성능 절약
    bool IsGameViewVisible() const { return m_GameViewVisible; }
    bool IsSceneViewVisible() const { return m_SceneViewVisible; }

    // "Align to Game Camera" 버튼이 눌렸는지 (한 번 읽으면 false로)
    bool ConsumeAlignRequest();

    // GraphicsClass가 씬 Update 여부를 정할 때 사용
    bool IsPlaying() const { return m_PlayState == PlayState::Play; }

    // Hierarchy에서 선택된 오브젝트 (8단계 Inspector가 사용)
    GameObject* GetSelected() const { return m_Selected; }

    static bool HandleWindowMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    void DrawMainMenuBar();
    void DrawDockSpace();
    void DrawGameView();
    void DrawSceneView();
    void DrawFullscreenGameView();
    void DrawInspector();
    void DrawTransformInspector(GameObject* gameObject);
    void DrawPlayButton();

    void DrawHierarchy();
    void DrawGameObjectNode(GameObject* gameObject);
    void ApplyPendingHierarchyChanges(Scene* scene);

    void Select(GameObject* gameObject);
    void RefreshSelection();
    GameObject* FindGameObjectByName(const std::string& name) const;

    void Play();
    void Stop();
    void OpenScene(SceneType type);   // Edit 모드에서만

    void DrawTextureFit(RenderTexture* texture);
    void DrawTexture(RenderTexture* texture, float width, float height);

    // Hierarchy에서 마우스를 누른 노드 (뗄 때 선택 판정용, 비교만 하고 접근은 안 함)
    GameObject* m_PressedNode = nullptr;

private:
    bool m_Initialized = false;
    bool m_Visible = false;
    bool m_PreviousF1Pressed = false;
    bool m_ShowDemoWindow = false;

    // Scene 창 텍스처를 다시 만들 때 필요
    ID3D11Device* m_Device = nullptr;
    ID3D11DeviceContext* m_DeviceContext = nullptr;

    // EditorUI가 소유
    RenderTexture* m_GameView = nullptr;    // 게임 해상도 고정
    RenderTexture* m_SceneView = nullptr;   // Scene 창 크기를 따라감
    EditorCamera m_EditorCamera;            // 값으로 소유 (EditorUI와 수명 같음)

    bool m_GameViewVisible = true;
    bool m_SceneViewVisible = true;
    bool m_SceneViewControlling = false;    // Scene 창에서 우클릭 중
    bool m_AlignRequested = false;

    bool m_GameViewHovered = false;   // Game 화면 위에 마우스가 있음 (게임에 마우스 전달)
    bool m_GameViewFocused = false;   // Game 창이 포커스 (게임 키보드 입력 허용)

    // GraphicsClass가 소유, EditorUI는 빌려 씀 (연관)
    SceneManager* m_SceneManager = nullptr;

    PlayState m_PlayState = PlayState::Edit;

    // Play 누르기 전에 열어둔 씬 (Stop하면 이 씬으로 돌아감)
    // 에디터에만 있는 개념이라 SceneManager가 아니라 여기서 기억
    SceneType m_EditScene = SceneType::Sakura;


    // ---- Hierarchy ----
    // 선택된 오브젝트. 씬이 바뀌면 이 포인터는 지워진 메모리를 가리키게 되므로
    // 이름을 따로 기억했다가 새 씬에서 다시 찾는다
    GameObject* m_Selected = nullptr;
    std::string m_SelectedName;
    unsigned int m_SeenLoadCount = 0;

    // 트리를 그리는 도중에 목록을 바꾸면 안 되므로 예약만 해두고 다 그린 뒤 적용
    GameObject* m_PendingDelete = nullptr;
    GameObject* m_PendingReparentChild = nullptr;
    GameObject* m_PendingReparentParent = nullptr;   // nullptr = 루트로
    bool m_PendingReparent = false;


    // ---- Inspector ----
    // 지금 Inspector가 보여주는 오브젝트 (바뀌면 아래 값들을 새로 채움)
    GameObject* m_InspectorTarget = nullptr;
    char m_NameBuffer[128] = {};

    // 회전 표시용 오일러 각 캐시
    // 쿼터니언 -> 오일러 변환은 답이 여러 개라 매 프레임 다시 구하면 숫자가 튐
    DirectX::XMFLOAT3 m_EulerCache = { 0.0f, 0.0f, 0.0f };
    DirectX::XMFLOAT4 m_EulerSourceRotation = { 0.0f, 0.0f, 0.0f, 1.0f };


    // 컴포넌트 목록을 그리는 도중에 지우면 안 되므로 예약
    Component* m_PendingRemoveComponent = nullptr;

};