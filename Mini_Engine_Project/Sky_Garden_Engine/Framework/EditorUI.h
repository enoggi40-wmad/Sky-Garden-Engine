#pragma once

#include <windows.h>

#include "EditorCamera.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
class RenderTexture;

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
        int gameWidth, int gameHeight);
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

    static bool HandleWindowMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    void DrawMainMenuBar();
    void DrawDockSpace();
    void DrawGameView();
    void DrawSceneView();
    void DrawFullscreenGameView();
    void DrawPlaceholderWindows();

    void DrawTextureFit(RenderTexture* texture);
    void DrawTexture(RenderTexture* texture, float width, float height);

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
};