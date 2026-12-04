#pragma once

#include <windows.h>

struct ID3D11Device;
struct ID3D11DeviceContext;
class RenderTexture;

// =====================================================
// EditorUI
// 에디터 화면(ImGui)을 담당하는 클래스
// - ImGui 초기화 / 매 프레임 그리기 / 해제
// - Game 창용 RenderTexture를 소유 (에디터가 없으면 필요 없으니까)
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

    // 매 프레임: F1 토글, 게임 입력 차단
    void Update();

    // 매 프레임 마지막: 백버퍼에 에디터 UI 그리기
    void Render();

    bool IsVisible() const { return m_Visible; }
    void SetVisible(bool visible);

    // GraphicsClass가 게임 화면을 그릴 도화지
    RenderTexture* GetGameViewTexture() const { return m_GameView; }

    static bool HandleWindowMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    void DrawMainMenuBar();
    void DrawDockSpace();
    void DrawGameView();
    void DrawFullscreenGameView();
    void DrawPlaceholderWindows();

    // 텍스처를 비율 유지해서 남은 영역 가운데에 그림
    void DrawTextureFit(RenderTexture* texture);

private:
    bool m_Initialized = false;
    bool m_Visible = false;
    bool m_PreviousF1Pressed = false;
    bool m_ShowDemoWindow = false;

    // Game 창용 도화지 (EditorUI가 소유)
    RenderTexture* m_GameView = nullptr;
};