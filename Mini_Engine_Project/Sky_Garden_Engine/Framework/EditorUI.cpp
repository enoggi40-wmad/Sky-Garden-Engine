#include "EditorUI.h"

#include "imgui/imgui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"

#include <d3d11.h>
#include <cstdint>
#include <algorithm>

#include "DirectInputClass.h"
#include "RenderTexture.h"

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
    int gameWidth, int gameHeight)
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

    // Game 창용 도화지 (게임 해상도 고정)
    m_GameView = new RenderTexture;

    if (!m_GameView->Initialize(device, gameWidth, gameHeight))
        return false;

    m_Initialized = true;

    SetVisible(true);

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
    }

    m_PreviousF1Pressed = f1Pressed;

    ImGuiIO& io = ImGui::GetIO();

    DirectInputClass::Get().SetMouseBlocked(m_Visible && io.WantCaptureMouse);
    DirectInputClass::Get().SetKeyboardBlocked(m_Visible && io.WantCaptureKeyboard);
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
        // 에디터 모드: 메뉴바 + 도킹 + 각 창
        DrawMainMenuBar();
        DrawDockSpace();
        DrawGameView();
        DrawPlaceholderWindows();

        if (m_ShowDemoWindow)
        {
            ImGui::ShowDemoWindow(&m_ShowDemoWindow);
        }
    }
    else
    {
        // F1로 숨긴 상태: 게임 화면만 창 전체에 (비율 유지)
        DrawFullscreenGameView();
    }

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void EditorUI::DrawMainMenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("Window"))
        {
            ImGui::MenuItem("ImGui Demo", nullptr, &m_ShowDemoWindow);
            ImGui::EndMenu();
        }

        ImGui::TextDisabled("   F1: Hide Editor");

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
    // 여백 없이 꽉 채우기
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("Game");
    ImGui::PopStyleVar();

    DrawTextureFit(m_GameView);

    ImGui::End();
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

void EditorUI::DrawPlaceholderWindows()
{
    ImGui::Begin("Hierarchy");
    ImGui::TextDisabled("Step 7");
    ImGui::End();

    ImGui::Begin("Inspector");
    ImGui::TextDisabled("Step 8");
    ImGui::End();

    ImGui::Begin("Scene");
    ImGui::TextDisabled("Step 4");
    ImGui::End();
}

bool EditorUI::HandleWindowMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (ImGui::GetCurrentContext() == nullptr)
        return false;

    return ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam) != 0;
}