////////////////////////////////////////////////////////////////////////////////
// Filename: graphicsclass.cpp
////////////////////////////////////////////////////////////////////////////////
#include "graphicsclass.h"
#include "SceneManager.h"
#include "InputManager.h"
#include "Transform.h"
#include "Scene.h"
#include "EditorUI.h"
#include "EditorCamera.h"

#include "RenderTexture.h"

#include <chrono>


GraphicsClass::GraphicsClass()
{
    m_D3D = nullptr;

    // ShaderManager
    m_ShaderManager = nullptr;

    // Scene Manager
    m_SceneManager = nullptr;

    // Resource Manager
    m_ResourceManager = nullptr;

    // Text
    m_Text = nullptr;
}


GraphicsClass::GraphicsClass(const GraphicsClass& other)
{
}


GraphicsClass::~GraphicsClass()
{
}


bool GraphicsClass::Initialize(
    int screenWidth,
    int screenHeight,
    HWND hwnd)
{
    bool result;

    // 게임 해상도: 에디터에서는 창(1600x900)과 별개로 800x600 고정
    // 에디터가 없으면 창 크기 그대로 (PA3 제출용과 동일)
    int gameWidth = EDITOR_ENABLED ? GAME_VIEW_WIDTH : screenWidth;
    int gameHeight = EDITOR_ENABLED ? GAME_VIEW_HEIGHT : screenHeight;

    InputManager::SetWindowHandle(hwnd);


    // =====================================================
    // Direct3D
    // =====================================================

    m_D3D = new D3DClass;

    if (!m_D3D)
    {
        return false;
    }


    result = m_D3D->Initialize(
        screenWidth,
        screenHeight,
        VSYNC_ENABLED,
        hwnd,
        FULL_SCREEN,
        SCREEN_DEPTH,
        SCREEN_NEAR
    );

    if (!result)
    {
        MessageBox(
            hwnd,
            L"Could not initialize Direct3D.",
            L"Error",
            MB_OK
        );

        return false;
    }

    // D3D는 창 크기로 만들고(스왑체인), 투영 행렬만 게임 해상도로
    if (EDITOR_ENABLED)
    {
        m_D3D->SetProjectionSize(gameWidth, gameHeight);
    }


    // =====================================================
    // Resource Manager
    // =====================================================

    m_ResourceManager = new ResourceManager;

    if (!m_ResourceManager)
    {
        return false;
    }


    m_ResourceManager->Initialize(
        m_D3D->GetDevice(),
        gameWidth,
        gameHeight
    );


    // =====================================================
    // Scene Manager
    // =====================================================

    m_SceneManager = new SceneManager;

    if (!m_SceneManager)
    {
        return false;
    }


    if (!m_SceneManager->Initialize(
        m_ResourceManager))
    {
        return false;
    }


    // =====================================================
    // Shader Manager
    // =====================================================

    m_ShaderManager = new ShaderManager;

    if (!m_ShaderManager)
    {
        return false;
    }


    result = m_ShaderManager->Initialize(
        m_D3D->GetDevice(),
        hwnd
    );

    if (!result)
    {
        MessageBox(
            hwnd,
            L"Could not initialize the shader manager.",
            L"Error",
            MB_OK
        );

        return false;
    }

    
    m_PerformanceMonitor.Initialize(
        gameWidth,
        gameHeight
    );

	// =====================================================
	// Text
	// =====================================================
    m_Text = new TextClass;

    if (!m_Text)
    {
        return false;
    }

    XMMATRIX baseViewMatrix =
        XMMatrixTranslation(0.0f, 0.0f, 1.0f);

    if (!m_Text->Initialize(
        m_D3D->GetDevice(),
        m_D3D->GetDeviceContext(),
        hwnd,
        gameWidth,
        gameHeight,
        baseViewMatrix))
    {
        return false;
    }

    // =====================================================
    // Editor UI (ImGui)
    // =====================================================

    if (EDITOR_ENABLED)
    {
        m_EditorUI = new EditorUI;

        if (!m_EditorUI->Initialize(hwnd, m_D3D->GetDevice(), m_D3D->GetDeviceContext(),
                                    gameWidth, gameHeight, m_SceneManager))
        {
            MessageBox(hwnd, L"Could not initialize the editor UI.", L"Error", MB_OK);
            return false;
        }
    }


    return true;
}




bool GraphicsClass::Frame(int fps, int cpu)
{
    static auto previousTime =
        std::chrono::steady_clock::now();

    auto currentTime =
        std::chrono::steady_clock::now();

    std::chrono::duration<float> elapsedTime =
        currentTime - previousTime;

    float deltaTime = elapsedTime.count();

    previousTime = currentTime;

    // =====================================================
    // F3: Dirty Flag ON/OFF
    // =====================================================

    bool f3Pressed =
        (GetAsyncKeyState(VK_F3) & 0x8000) != 0;

    if (f3Pressed && !m_PreviousF3Pressed)
    {
        Transform::s_UseDirtyFlag =
            !Transform::s_UseDirtyFlag;
    }

    m_PreviousF3Pressed = f3Pressed;


    // =====================================================
    // F4: Performance Monitor ON/OFF
    // =====================================================

    bool f4Pressed =
        (GetAsyncKeyState(VK_F4) & 0x8000) != 0;

    if (f4Pressed && !m_PreviousF4Pressed)
    {
        m_ShowPerformanceMonitor =
            !m_ShowPerformanceMonitor;
    }

    m_PreviousF4Pressed = f4Pressed;

    // =====================================================
    // F5 ~ F8: Phong 조명 항목 / 노멀맵 ON/OFF
    // =====================================================

    // 눌린 순간에만 값을 뒤집는 함수
    auto toggleOnPress =
        [](int key, bool& previousPressed, bool& value)
        {
            bool pressed = (GetAsyncKeyState(key) & 0x8000) != 0;

            if (pressed && !previousPressed)
            {
                value = !value;
            }

            previousPressed = pressed;
        };

    toggleOnPress(VK_F5, m_PreviousF5Pressed, RenderSettings::useAmbient);
    toggleOnPress(VK_F6, m_PreviousF6Pressed, RenderSettings::useDiffuse);
    toggleOnPress(VK_F7, m_PreviousF7Pressed, RenderSettings::useSpecular);
    toggleOnPress(VK_F8, m_PreviousF8Pressed, RenderSettings::useNormalMap);

    // Editor UI: F1 토글 + 게임 입력 차단 (Scene Update 전에)
    if (m_EditorUI)
    {
        m_EditorUI->Update();
    }

    // =====================================================
    // Performance Monitor Update
    // =====================================================

    m_PerformanceMonitor.Update(
        fps,
        cpu,
        deltaTime
    );


    m_PerformanceTextTimer += deltaTime;

    // 0.5초마다 통계 및 텍스트 갱신
    if (m_PerformanceTextTimer >= 0.5f)
    {
        Scene* currentScene =
            m_SceneManager->GetCurrentScene();

        // Scene Statistics
        if (currentScene)
        {
            m_PerformanceMonitor.SetObjectCount(
                currentScene->GetObjectCount()
            );

            m_PerformanceMonitor.SetPolygonCount(
                currentScene->GetPolygonCount()
            );
        }
        else
        {
            m_PerformanceMonitor.SetObjectCount(0);
            m_PerformanceMonitor.SetPolygonCount(0);
        }

        // HUD Update
        if (!m_Text->SetPerformanceInfo(
            m_PerformanceMonitor.GetFPS(),
            m_PerformanceMonitor.GetCPUUsage(),
            m_PerformanceMonitor.GetFrameTime(),
            m_PerformanceMonitor.GetMemoryUsageMB(),
            m_PerformanceMonitor.GetObjectCount(),
            m_PerformanceMonitor.GetPolygonCount(),
            m_PerformanceMonitor.GetScreenWidth(),
            m_PerformanceMonitor.GetScreenHeight(),
            Transform::s_UseDirtyFlag,
            m_D3D->GetDeviceContext()
        ))
        {
            return false;
        }

        m_PerformanceTextTimer = 0.0f;
    }

    

        


    // =====================================================
    // Scene Update
    // =====================================================

    // 에디터 Edit 모드에서는 씬을 멈춤 (제출 빌드는 항상 Update)
    bool updateScene = !m_EditorUI || m_EditorUI->IsPlaying();

    if (updateScene)
    {
        m_SceneManager->Update(deltaTime);
    }


    // =====================================================
    // Render
    // =====================================================

    if (!Render())
        return false;

    return true;
}




bool GraphicsClass::Render()
{
    XMMATRIX projectionMatrix;
    XMMATRIX orthoMatrix;

    m_D3D->GetProjectionMatrix(projectionMatrix);
    m_D3D->GetOrthoMatrix(orthoMatrix);

    if (m_EditorUI)
    {
        ID3D11DeviceContext* context = m_D3D->GetDeviceContext();

        // 1. Game 창: 게임 카메라로 (탭이 보일 때만)
        if (m_EditorUI->IsGameViewVisible())
        {
            RenderTexture* gameView = m_EditorUI->GetGameViewTexture();

            gameView->SetRenderTarget(context);
            gameView->Clear(context, 1.0f, 0.0f, 1.0f, 1.0f);

            if (!RenderGame(projectionMatrix, orthoMatrix))
                return false;
        }

        // 2. Scene 창: 에디터 카메라로 (탭이 보일 때만)
        if (m_EditorUI->IsSceneViewVisible())
        {
            if (!RenderSceneView(projectionMatrix, orthoMatrix))
                return false;
        }

        // 3. 백버퍼로 돌아와서 에디터 UI
        m_D3D->SetBackBufferRenderTarget();
        m_D3D->BeginScene(0.1f, 0.1f, 0.1f, 1.0f);

        m_EditorUI->Render();
    }
    else
    {
        // 에디터 없음 (PA3 제출): 기존처럼 백버퍼에 바로
        m_D3D->BeginScene(1.0f, 0.0f, 1.0f, 1.0f);

        if (!RenderGame(projectionMatrix, orthoMatrix))
            return false;
    }

    m_D3D->EndScene();

    return true;
}


bool GraphicsClass::RenderGame(const XMMATRIX& projectionMatrix, const XMMATRIX& orthoMatrix)
{
    // =====================================================
    // Scene Render
    // =====================================================

    bool result =
        m_SceneManager->Render(
            m_D3D,
            m_D3D->GetDeviceContext(),
            m_ShaderManager,
            projectionMatrix,
            orthoMatrix
        );

    if (!result)
    {
        MessageBox(
            NULL,
            L"Scene Render Failed",
            L"Render Error",
            MB_OK
        );

        return false;
    }


    // =====================================================
    // Performance Monitor Render
    // =====================================================

    if (m_ShowPerformanceMonitor &&
        m_Text &&
        !m_SceneManager->IsTitleScene())
    {
        XMMATRIX worldMatrix;
        m_D3D->GetWorldMatrix(worldMatrix);

        m_D3D->TurnZBufferOff();
        m_D3D->TurnOnAlphaBlending();

        bool textResult = m_Text->Render(
            m_D3D->GetDeviceContext(),
            worldMatrix,
            orthoMatrix
        );

        m_D3D->TurnOffAlphaBlending();
        m_D3D->TurnZBufferOn();

        if (!textResult)
            return false;
    }

    return true;
}

bool GraphicsClass::RenderSceneView(const XMMATRIX& projectionMatrix, const XMMATRIX& orthoMatrix)
{
    ID3D11DeviceContext* context = m_D3D->GetDeviceContext();

    RenderTexture* sceneView = m_EditorUI->GetSceneViewTexture();
    EditorCamera* editorCamera = m_EditorUI->GetEditorCamera();

    // 처음 한 번, 또는 버튼을 눌렀을 때 에디터 카메라를 게임 카메라 위치로 맞춤
    Scene* scene = m_SceneManager->GetCurrentScene();

    bool alignRequested = m_EditorUI->ConsumeAlignRequest();

    if (scene && (alignRequested || !editorCamera->HasBeenAligned()))
    {
        CameraData gameCamera;

        if (scene->GetActiveCameraData(projectionMatrix, gameCamera))
        {
            editorCamera->LookFrom(gameCamera.position, gameCamera.forward);
        }
    }

    sceneView->SetRenderTarget(context);
    sceneView->Clear(context, 0.2f, 0.2f, 0.2f, 1.0f);

    // 투영 행렬은 Scene 창 비율에 맞게 따로 계산
    float aspect =
        static_cast<float>(sceneView->GetWidth()) /
        static_cast<float>(sceneView->GetHeight());

    CameraData camera = editorCamera->GetCameraData(aspect, SCREEN_NEAR, SCREEN_DEPTH);

    // HUD(성능 정보)는 게임 화면 전용이라 Scene 창에는 안 그림
    return m_SceneManager->RenderWithCamera(
        m_D3D, context, m_ShaderManager, camera, orthoMatrix);
}

void GraphicsClass::Shutdown()
{
	//=====================================================
	// Editor UI
	//=====================================================

    if (m_EditorUI)
    {
        m_EditorUI->Shutdown();
        delete m_EditorUI;
        m_EditorUI = nullptr;
    }

	// =====================================================
	// Text
	// =====================================================

    if (m_Text)
    {
        m_Text->Shutdown();
        delete m_Text;
        m_Text = nullptr;
    }

    // =====================================================
    // Scene Manager
    // =====================================================

    if (m_SceneManager)
    {
        m_SceneManager->Shutdown();

        delete m_SceneManager;
        m_SceneManager = nullptr;
    }


    // =====================================================
    // Resource Manager
    // =====================================================

    if (m_ResourceManager)
    {
        m_ResourceManager->Shutdown();

        delete m_ResourceManager;
        m_ResourceManager = nullptr;
    }


    // =====================================================
    // ShaderManager
    // =====================================================

    if (m_ShaderManager)
    {
        m_ShaderManager->Shutdown();

        delete m_ShaderManager;
        m_ShaderManager = nullptr;
    }


    // =====================================================
    // Direct3D
    // =====================================================

    if (m_D3D)
    {
        m_D3D->Shutdown();

        delete m_D3D;
        m_D3D = nullptr;
    }
}