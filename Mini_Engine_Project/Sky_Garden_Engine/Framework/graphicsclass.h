////////////////////////////////////////////////////////////////////////////////
// Filename: graphicsclass.h
////////////////////////////////////////////////////////////////////////////////
#ifndef _GRAPHICSCLASS_H_
#define _GRAPHICSCLASS_H_


///////////////////////
// MY CLASS INCLUDES //
///////////////////////
#include "d3dclass.h"
#include "ShaderManager.h"
#include "ResourceManager.h"
#include "PerformanceMonitor.h"
#include "textclass.h"

#include "RenderSettings.h"


/////////////
// GLOBALS //
/////////////
const bool FULL_SCREEN = false;
const bool VSYNC_ENABLED = true;
const float SCREEN_DEPTH = 3000.0f;
const float SCREEN_NEAR = 0.1f;

const bool EDITOR_ENABLED = true;    
//const bool EDITOR_ENABLED = false;   


// 에디터의 Game 창 해상도 (창 크기와 별개로 게임은 항상 이 크기 기준)
const int GAME_VIEW_WIDTH = 800;
const int GAME_VIEW_HEIGHT = 600;


////////////////////////////////////////////////////////////////////////////////
// Class name: GraphicsClass
////////////////////////////////////////////////////////////////////////////////
class SceneManager;
class EditorUI;

class GraphicsClass
{
public:
    GraphicsClass();
    GraphicsClass(const GraphicsClass&);
    ~GraphicsClass();

    bool Initialize(int, int, HWND);
    void Shutdown();
    bool Frame(int, int);

private:
    bool Render();
    // 씬 + HUD 그리기. 백버퍼든 RenderTexture든 지금 설정된 곳에 그림
    bool RenderGame(const XMMATRIX& projectionMatrix, const XMMATRIX& orthoMatrix);
    // 에디터 카메라로 Scene 창 텍스처에 그리기
    bool RenderSceneView(const XMMATRIX& projectionMatrix, const XMMATRIX& orthoMatrix);

    PerformanceMonitor m_PerformanceMonitor;

    TextClass* m_Text = nullptr;

    bool m_ShowPerformanceMonitor = true;
    bool m_PreviousF4Pressed = false;
    bool m_PreviousF3Pressed = false;

    bool m_PreviousF5Pressed = false;   // Ambient
    bool m_PreviousF6Pressed = false;   // Diffuse
    bool m_PreviousF7Pressed = false;   // Specular
    bool m_PreviousF8Pressed = false;   // Normal Map

    float m_PerformanceTextTimer = 0.0f;

private:
    // Direct3D
    D3DClass* m_D3D;

    // Texture Shader
    ShaderManager* m_ShaderManager;

    // Scene Manager
    SceneManager* m_SceneManager;

    // Resource Manager
    ResourceManager* m_ResourceManager;

    // Editor UI (ImGui). EDITOR_ENABLED가 false면 nullptr
    EditorUI* m_EditorUI = nullptr;
};

#endif