#include "EditorUI.h"

#include "imgui/imgui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"

#include <d3d11.h>
#include <cstdint>
#include <algorithm>
#include <cstring>

#include "DirectInputClass.h"
#include "RenderTexture.h"

#include "Scene.h"
#include "GameObject.h"
#include "ComponentInspector.h"
#include "ComponentFactory.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// 게임 화면을 그릴 때만 블렌딩을 끄는 콜백
// 씬에 반투명 물체(벚꽃잎 등)가 있으면 텍스처의 알파가 1보다 작아지는데,
// ImGui는 기본으로 알파 블렌딩을 켜고 그려서 게임 화면에 구멍이 뚫려 보임
static void SetOpaqueBlendCallback(const ImDrawList*, const ImDrawCmd*)
{
    ImGui_ImplDX11_RenderState* state = ImGui_ImplDX11_GetRenderState();

    // nullptr = DX11 기본 블렌드 상태 (블렌딩 꺼짐)
    state->DeviceContext->OMSetBlendState(nullptr, nullptr, 0xffffffff);
}

EditorUI::EditorUI()
{
}

EditorUI::~EditorUI()
{
}

bool EditorUI::Initialize(HWND hwnd, ID3D11Device* device, ID3D11DeviceContext* deviceContext,
    int gameWidth, int gameHeight, SceneManager* sceneManager)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui::StyleColorsDark();

    if (!ImGui_ImplWin32_Init(hwnd))
        return false;

    if (!ImGui_ImplDX11_Init(device, deviceContext))
        return false;

    m_Device = device;
    m_DeviceContext = deviceContext;

    // Game 창용 도화지 (게임 해상도 고정)
    m_GameView = new RenderTexture;

    if (!m_GameView->Initialize(device, gameWidth, gameHeight))
        return false;

    // Scene 창용 도화지 (일단 같은 크기로 만들고, 창 크기에 맞게 다시 만듦)
    m_SceneView = new RenderTexture;

    if (!m_SceneView->Initialize(device, gameWidth, gameHeight))
        return false;

    m_Initialized = true;

    SetVisible(true);

    // 에디터는 Sakura 씬을 열어둔 Edit 상태로 시작
    // (제출 빌드는 SceneManager::Initialize 그대로 Title부터)
    m_SceneManager = sceneManager;
    OpenScene(SceneType::Sakura);

    return true;
}

void EditorUI::Shutdown()
{
    if (!m_Initialized)
        return;

    SetVisible(false);

    if (m_GameView)
    {
        m_GameView->Shutdown();
        delete m_GameView;
        m_GameView = nullptr;
    }

    if (m_SceneView)
    {
        m_SceneView->Shutdown();
        delete m_SceneView;
        m_SceneView = nullptr;
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    m_Initialized = false;
}

void EditorUI::SetVisible(bool visible)
{
    if (m_Visible == visible)
        return;

    m_Visible = visible;

    ShowCursor(visible ? TRUE : FALSE);

    if (!visible)
    {
        DirectInputClass::Get().SetMouseBlocked(false);
        DirectInputClass::Get().SetKeyboardBlocked(false);
    }
}

void EditorUI::Update()
{
    if (!m_Initialized)
        return;

    bool f1Pressed = (GetAsyncKeyState(VK_F1) & 0x8000) != 0;

    if (f1Pressed && !m_PreviousF1Pressed)
    {
        SetVisible(!m_Visible);

        // 게임 화면만 보는데 멈춰 있으면 이상하니까 자동으로 Play
        if (!m_Visible && !IsPlaying())
        {
            Play();
        }
    }

    m_PreviousF1Pressed = f1Pressed;

    ImGuiIO& io = ImGui::GetIO();
    bool playing = IsPlaying();

    // 게임 마우스: Play 중이고 Game 화면 위에 있을 때만
    DirectInputClass::Get().SetMouseBlocked(
        m_Visible && (!playing || !m_GameViewHovered));

    // 게임 키보드: Play 중이고 Game 창이 포커스일 때만
    // (Scene 창에서 WASD로 날아다닐 때 캐릭터가 같이 걷지 않게)
    DirectInputClass::Get().SetKeyboardBlocked(
        m_Visible && (!playing || !m_GameViewFocused || io.WantCaptureKeyboard || m_SceneViewControlling));
}

void EditorUI::Render()
{
    if (!m_Initialized)
        return;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    if (m_Visible)
    {
        DrawMainMenuBar();

        // 메뉴바의 Stop / Scene 메뉴가 방금 씬을 바꿨을 수 있으니 여기서 확인
        // (게임 코드의 씬 전환은 Update에서 이미 일어났음)
        RefreshSelection();

        DrawDockSpace();
        DrawGameView();
        DrawSceneView();

        DrawHierarchy();
        DrawInspector();   // Hierarchy 다음: 삭제가 적용된 뒤라 m_Selected가 안전

        if (m_ShowDemoWindow)
        {
            ImGui::ShowDemoWindow(&m_ShowDemoWindow);
        }
    }
    else
    {
        // F1로 숨긴 상태: 게임 화면만 창 전체에
        m_GameViewVisible = true;
        m_SceneViewVisible = false;
        m_SceneViewControlling = false;
        m_GameViewHovered = true;   // 숨김 모드: 화면 전체가 게임
        m_GameViewFocused = true;

        DrawFullscreenGameView();
    }

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void EditorUI::DrawMainMenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        // Scene: Edit 모드에서만 다른 씬 열기 (Play 중엔 회색)
        if (ImGui::BeginMenu("Scene", !IsPlaying()))
        {
            if (ImGui::MenuItem("Title", nullptr, m_EditScene == SceneType::Title))
                OpenScene(SceneType::Title);

            if (ImGui::MenuItem("Sakura", nullptr, m_EditScene == SceneType::Sakura))
                OpenScene(SceneType::Sakura);

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Window"))
        {
            ImGui::MenuItem("ImGui Demo", nullptr, &m_ShowDemoWindow);
            ImGui::EndMenu();
        }

        ImGui::TextDisabled("   F1: Hide Editor");

        DrawPlayButton();

        ImGui::EndMainMenuBar();
    }
}

void EditorUI::DrawDockSpace()
{
    // 이제 게임 화면이 Game 창 안에 있으니 가운데를 투명하게 할 필요 없음
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
}

void EditorUI::DrawGameView()
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    m_GameViewVisible = ImGui::Begin("Game");
    ImGui::PopStyleVar();

    m_GameViewHovered = false;
    m_GameViewFocused = ImGui::IsWindowFocused();

    if (m_GameViewVisible)
    {
        DrawTextureFit(m_GameView);

        m_GameViewHovered = ImGui::IsItemHovered();
    }

    ImGui::End();
}

void EditorUI::DrawSceneView()
{
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    m_SceneViewVisible = ImGui::Begin("Scene");
    ImGui::PopStyleVar();

    if (m_SceneViewVisible)
    {
        // 툴바
        if (ImGui::SmallButton("Align to Game Camera"))
        {
            m_AlignRequested = true;
        }

        ImGui::SameLine();
        ImGui::TextDisabled("RMB drag: look  WASD/QE: move  Shift: fast");

        ImVec2 available = ImGui::GetContentRegionAvail();

        int width = static_cast<int>(available.x);
        int height = static_cast<int>(available.y);

        if (width > 0 && height > 0)
        {
            // Scene 창 크기가 바뀌면 도화지를 그 크기로 다시 만듦
            if (width != m_SceneView->GetWidth() || height != m_SceneView->GetHeight())
            {
                m_SceneView->Initialize(m_Device, width, height);

                // 새로 만든 텍스처는 이번 프레임에 아직 안 그려졌으니 지워둠
                m_SceneView->Clear(m_DeviceContext, 0.2f, 0.2f, 0.2f, 1.0f);
            }

            DrawTexture(m_SceneView, available.x, available.y);

            // 이미지 위에서 우클릭하면 카메라 조작 시작
            if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            {
                m_SceneViewControlling = true;
            }
        }
    }

    // 우클릭을 떼면 조작 끝 (창 밖으로 나가도 누르고 있는 동안은 계속)
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Right))
    {
        m_SceneViewControlling = false;
    }

    if (m_SceneViewControlling)
    {
        m_EditorCamera.Update(ImGui::GetIO().DeltaTime);
    }

    ImGui::End();
}

void EditorUI::DrawTexture(RenderTexture* texture, float width, float height)
{
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    drawList->AddCallback(SetOpaqueBlendCallback, nullptr);
    ImGui::Image((ImTextureID)(intptr_t)texture->GetShaderResourceView(), ImVec2(width, height));
    drawList->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
}

bool EditorUI::ConsumeAlignRequest()
{
    bool requested = m_AlignRequested;
    m_AlignRequested = false;
    return requested;
}

void EditorUI::DrawPlayButton()
{
    const float buttonWidth = 70.0f;

    // 메뉴바 가운데
    ImGui::SetCursorPosX((ImGui::GetWindowWidth() - buttonWidth) * 0.5f);

    if (IsPlaying())
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.15f, 0.15f, 1.0f));

        if (ImGui::Button("Stop", ImVec2(buttonWidth, 0.0f)))
            Stop();

        ImGui::PopStyleColor();
    }
    else
    {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.45f, 0.20f, 1.0f));

        if (ImGui::Button("Play", ImVec2(buttonWidth, 0.0f)))
            Play();

        ImGui::PopStyleColor();
    }
}

void EditorUI::Play()
{
    // Edit 모드에선 Update가 안 돌아서 씬이 처음 상태 그대로라 다시 로드할 필요 없음
    m_PlayState = PlayState::Play;

    // 바로 조작할 수 있게 Game 창에 포커스
    ImGui::SetWindowFocus("Game");
}

void EditorUI::Stop()
{
    m_PlayState = PlayState::Edit;

    // 씬을 코드로 만드는 구조라 다시 로드하는 게 가장 확실한 복원
    // (Play 중에 Title -> Sakura로 넘어갔어도 열어둔 씬으로 돌아감)
    // EditorCamera는 씬 밖에 있어서 위치가 그대로 유지됨
    if (m_SceneManager)
    {
        m_SceneManager->LoadScene(m_EditScene);
    }
}

void EditorUI::OpenScene(SceneType type)
{
    // Play 중에는 에디터가 씬을 바꾸지 않음 (게임 코드의 씬 전환은 허용)
    if (IsPlaying() || !m_SceneManager)
        return;

    m_EditScene = type;
    m_SceneManager->LoadScene(type);

    // 다른 씬이니까 에디터 카메라를 그 씬의 게임 카메라 위치로 다시 맞춤
    m_EditorCamera.ResetAlignment();
}

void EditorUI::DrawFullscreenGameView()
{
    const ImGuiViewport* viewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);

    // NoInputs: 이 창이 마우스를 가져가지 않게 (게임 입력이 막히면 안 됨)
    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoInputs |
        ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoDocking |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoBackground;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("##FullscreenGame", nullptr, flags);
    ImGui::PopStyleVar();

    DrawTextureFit(m_GameView);

    ImGui::End();
}

void EditorUI::DrawTextureFit(RenderTexture* texture)
{
    if (!texture)
        return;

    ImVec2 available = ImGui::GetContentRegionAvail();

    if (available.x <= 0.0f || available.y <= 0.0f)
        return;

    float textureWidth = static_cast<float>(texture->GetWidth());
    float textureHeight = static_cast<float>(texture->GetHeight());

    // 가로, 세로 중 더 작은 배율에 맞춰야 잘리지 않음 (남는 쪽은 검은 여백)
    float scale = (std::min)(available.x / textureWidth, available.y / textureHeight);

    ImVec2 imageSize(textureWidth * scale, textureHeight * scale);

    // 가운데 정렬
    ImVec2 cursor = ImGui::GetCursorPos();
    ImGui::SetCursorPos(ImVec2(
        cursor.x + (available.x - imageSize.x) * 0.5f,
        cursor.y + (available.y - imageSize.y) * 0.5f));

    ImDrawList* drawList = ImGui::GetWindowDrawList();

    drawList->AddCallback(SetOpaqueBlendCallback, nullptr);

    // DX11 백엔드는 SRV 포인터를 텍스처 ID로 사용
    ImGui::Image((ImTextureID)(intptr_t)texture->GetShaderResourceView(), imageSize);

    // 블렌드 상태를 ImGui 기본으로 되돌림
    drawList->AddCallback(ImGui::GetPlatformIO().DrawCallback_ResetRenderState, nullptr);
}

// 쿼터니언 4개 값이 완전히 같은지 (캐시가 아직 유효한지 확인용)
static bool SameRotation(const DirectX::XMFLOAT4& a, const DirectX::XMFLOAT4& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z && a.w == b.w;
}

void EditorUI::DrawInspector()
{
    ImGui::Begin("Inspector");

    GameObject* selected = m_Selected;

    if (!selected)
    {
        m_InspectorTarget = nullptr;
        ImGui::TextDisabled("No object selected");
        ImGui::End();
        return;
    }

    // 선택이 바뀌었으면 이름 칸, 회전 캐시를 새로 채움
    if (selected != m_InspectorTarget)
    {
        m_InspectorTarget = selected;

        strncpy_s(m_NameBuffer, selected->GetName().c_str(), _TRUNCATE);

        m_EulerCache = selected->transform.GetLocalEulerAngles();
        m_EulerSourceRotation = selected->transform.GetLocalRotation();
    }

    // 이름: Enter를 눌러야 적용
    // m_SelectedName은 일부러 안 바꿈 -> Stop하면 코드의 원래 이름으로 다시 만들어지므로
    // 원래 이름으로 찾아야 선택이 유지됨
    if (ImGui::InputText("Name", m_NameBuffer, sizeof(m_NameBuffer), ImGuiInputTextFlags_EnterReturnsTrue))
    {
        if (m_NameBuffer[0] != '\0')
        {
            selected->SetName(m_NameBuffer);
        }
    }

    ImGui::Separator();

    DrawTransformInspector(selected);


    // 컴포넌트마다 접을 수 있는 칸 하나
    Scene* scene = m_SceneManager ? m_SceneManager->GetCurrentScene() : nullptr;

    for (Component* component : selected->GetComponents())
    {
        // 같은 타입 컴포넌트가 두 개여도 ImGui가 구분하도록 포인터를 ID로
        ImGui::PushID(component);

        std::string typeName = ComponentInspector::GetTypeName(component);

        bool open = ImGui::CollapsingHeader(typeName.c_str(), ImGuiTreeNodeFlags_DefaultOpen);

        // 칸 제목 우클릭 -> Remove (지금 목록을 도는 중이라 예약만)
        if (ImGui::BeginPopupContextItem())
        {
            if (ImGui::MenuItem("Remove Component"))
            {
                m_PendingRemoveComponent = component;
            }

            ImGui::EndPopup();
        }

        if (open)
        {
            ComponentInspector::Draw(component, scene);
        }

        ImGui::PopID();
    }

    // 목록을 다 그린 뒤 실제로 지움
    if (m_PendingRemoveComponent)
    {
        selected->RemoveComponent(m_PendingRemoveComponent);
        m_PendingRemoveComponent = nullptr;
    }

    // Add Component : 팩토리에 등록된 이름 목록
    ImGui::Separator();

    if (ImGui::Button("Add Component", ImVec2(-1.0f, 0.0f)))
    {
        ImGui::OpenPopup("AddComponentPopup");
    }

    if (ImGui::BeginPopup("AddComponentPopup"))
    {
        for (const std::string& name : ComponentFactory::GetNames())
        {
            if (ImGui::MenuItem(name.c_str()))
            {
                // AddComponent -> NotifyComponentAdded -> OnComponentAdded (6단계)
                ComponentFactory::Create(name, selected);
            }
        }

        ImGui::EndPopup();
    }

    ImGui::End();
}

void EditorUI::DrawTransformInspector(GameObject* gameObject)
{
    if (!ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen))
        return;

    Transform& transform = gameObject->transform;

    // 위치: 부모 기준 로컬 값 (Unity Inspector와 같음)
    XMFLOAT3 position = transform.GetLocalPosition();

    if (ImGui::DragFloat3("Position", &position.x, 0.1f))
    {
        transform.SetLocalPosition(position);
    }

    // 회전: 게임 코드가 회전을 바꿨으면(Play 중 등) 그때만 캐시를 다시 계산
    XMFLOAT4 rotation = transform.GetLocalRotation();

    if (!SameRotation(rotation, m_EulerSourceRotation))
    {
        m_EulerCache = transform.GetLocalEulerAngles();
        m_EulerSourceRotation = rotation;
    }

    // 드래그는 캐시를 바꾸고, 그 값으로 쿼터니언을 만듦 (반대 방향 변환을 안 하니까 숫자가 안 튐)
    if (ImGui::DragFloat3("Rotation", &m_EulerCache.x, 0.5f))
    {
        transform.SetLocalEulerAngles(m_EulerCache);
        m_EulerSourceRotation = transform.GetLocalRotation();
    }

    XMFLOAT3 scale = transform.GetLocalScale();

    if (ImGui::DragFloat3("Scale", &scale.x, 0.01f))
    {
        transform.SetLocalScale(scale);
    }
}

void EditorUI::Select(GameObject* gameObject)
{
    m_Selected = gameObject;
    m_SelectedName = gameObject ? gameObject->GetName() : "";
}

void EditorUI::RefreshSelection()
{
    if (!m_SceneManager)
        return;

    unsigned int loadCount = m_SceneManager->GetLoadCount();

    if (loadCount == m_SeenLoadCount)
        return;

    m_SeenLoadCount = loadCount;

    // 예전 씬의 오브젝트는 이미 delete됨 -> 포인터는 버리고 이름으로 다시 찾기
    // Stop 후에는 같은 이름의 새 오브젝트가 다시 선택돼서 선택이 유지되는 것처럼 보임
    m_Selected = nullptr;
    m_InspectorTarget = nullptr;   // 새 오브젝트가 우연히 같은 주소일 수 있으니 강제로 새로 채우게

    if (!m_SelectedName.empty())
    {
        m_Selected = FindGameObjectByName(m_SelectedName);
    }
}

GameObject* EditorUI::FindGameObjectByName(const std::string& name) const
{
    Scene* scene = m_SceneManager ? m_SceneManager->GetCurrentScene() : nullptr;

    if (!scene)
        return nullptr;

    for (GameObject* gameObject : scene->GetGameObjects())
    {
        if (gameObject->GetName() == name)
            return gameObject;
    }

    return nullptr;
}

void EditorUI::DrawHierarchy()
{
    ImGui::Begin("Hierarchy");

    Scene* scene = m_SceneManager ? m_SceneManager->GetCurrentScene() : nullptr;

    if (scene)
    {
        ImGui::TextDisabled("%d objects", scene->GetObjectCount());
        ImGui::Separator();

        // 루트(부모 없는 오브젝트)만 여기서 그리고, 자식은 DrawGameObjectNode가 재귀로
        for (GameObject* gameObject : scene->GetGameObjects())
        {
            if (!gameObject->GetParent())
            {
                DrawGameObjectNode(gameObject);
            }
        }

        // Delete 키로 삭제 (Hierarchy 창이 포커스일 때만)
        if (m_Selected &&
            ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
            ImGui::IsKeyPressed(ImGuiKey_Delete))
        {
            m_PendingDelete = m_Selected;
        }

        // 남은 빈 공간: 클릭하면 선택 해제, 여기에 드롭하면 부모 없는(루트) 오브젝트로
        ImVec2 rest = ImGui::GetContentRegionAvail();

        if (rest.x > 1.0f)
        {
            ImGui::InvisibleButton("##HierarchyEmpty", ImVec2(rest.x, (std::max)(rest.y, 20.0f)));

            if (ImGui::IsItemClicked())
            {
                Select(nullptr);
            }

            if (ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT"))
                {
                    m_PendingReparentChild = *(GameObject**)payload->Data;
                    m_PendingReparentParent = nullptr;
                    m_PendingReparent = true;
                }

                ImGui::EndDragDropTarget();
            }
        }
    }

    ImGui::End();

    // 트리를 다 그린 뒤에 실제로 바꿈
    ApplyPendingHierarchyChanges(scene);
}

void EditorUI::DrawGameObjectNode(GameObject* gameObject)
{
    const std::vector<GameObject*>& children = gameObject->GetChildren();

    ImGuiTreeNodeFlags flags =
        ImGuiTreeNodeFlags_OpenOnArrow |
        ImGuiTreeNodeFlags_OpenOnDoubleClick |
        ImGuiTreeNodeFlags_SpanAvailWidth;

    // 자식이 없으면 화살표 없는 잎(Leaf)
    if (children.empty())
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

    if (gameObject == m_Selected)
        flags |= ImGuiTreeNodeFlags_Selected;

    // 이름이 같은 오브젝트가 있어도 ImGui가 구분하도록 포인터를 ID로 사용
    bool open = ImGui::TreeNodeEx((void*)gameObject, flags, "%s", gameObject->GetName().c_str());

    // 선택은 누를 때가 아니라 "뗄 때"
    // 누를 때 선택하면, 다른 오브젝트를 Inspector 칸(Orbiter Center 등)으로
    // 끌어오려는 순간 Inspector가 그 오브젝트로 바뀌어 버림
    // 1. 누름 : 어떤 노드를 눌렀는지만 기억 (화살표 클릭은 제외)
    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
    {
        m_PressedNode = gameObject;
    }

    // 2. 뗌 : 누른 노드 위에서 떼고, 끌지 않았을 때만 선택
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
        m_PressedNode == gameObject &&
        ImGui::IsItemHovered())
    {
        ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);

        if (drag.x == 0.0f && drag.y == 0.0f)
            Select(gameObject);

        m_PressedNode = nullptr;
    }

    // 우클릭 메뉴
    if (ImGui::BeginPopupContextItem())
    {
        if (gameObject->GetParent() && ImGui::MenuItem("Unparent"))
        {
            m_PendingReparentChild = gameObject;
            m_PendingReparentParent = nullptr;
            m_PendingReparent = true;
        }

        if (ImGui::MenuItem("Delete"))
        {
            m_PendingDelete = gameObject;
        }

        ImGui::EndPopup();
    }

    // 드래그 시작: 끌고 가는 데이터 = GameObject 포인터
    if (ImGui::BeginDragDropSource())
    {
        ImGui::SetDragDropPayload("GAMEOBJECT", &gameObject, sizeof(GameObject*));
        ImGui::Text("%s", gameObject->GetName().c_str());
        ImGui::EndDragDropSource();
    }

    // 여기에 놓으면 이 오브젝트의 자식으로
    if (ImGui::BeginDragDropTarget())
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT"))
        {
            m_PendingReparentChild = *(GameObject**)payload->Data;
            m_PendingReparentParent = gameObject;
            m_PendingReparent = true;
        }

        ImGui::EndDragDropTarget();
    }

    if (open && !children.empty())
    {
        for (GameObject* child : children)
        {
            DrawGameObjectNode(child);
        }

        ImGui::TreePop();
    }
}

void EditorUI::ApplyPendingHierarchyChanges(Scene* scene)
{
    if (m_PendingReparent && m_PendingReparentChild)
    {
        // keepWorldTransform = true: 화면상 위치는 그대로, 로컬 값만 다시 계산
        // 자기 자신이나 자기 자손을 부모로 하려 하면 SetParent가 false로 거절함
        m_PendingReparentChild->SetParent(m_PendingReparentParent, true);
    }

    m_PendingReparent = false;
    m_PendingReparentChild = nullptr;
    m_PendingReparentParent = nullptr;

    if (m_PendingDelete && scene)
    {
        // 지울 오브젝트(또는 그 자식)가 선택돼 있을 수 있으니 선택부터 해제
        Select(nullptr);

        scene->DestroyGameObject(m_PendingDelete);
    }

    m_PendingDelete = nullptr;
}


bool EditorUI::HandleWindowMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui::GetCurrentContext() == nullptr)
        return false;

    return ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam) != 0;
}