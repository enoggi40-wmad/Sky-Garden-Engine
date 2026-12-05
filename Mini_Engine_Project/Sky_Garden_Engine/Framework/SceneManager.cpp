#include <Windows.h>
#include "SceneManager.h"

#include "Scene.h"
#include "ResourceManager.h"

#include "TitleScene.h"
#include "MainScene.h"

#include "SakuraScene.h"

#include "ShaderManager.h"




SceneManager::SceneManager()
{
    m_CurrentScene = nullptr;
    m_ResourceManager = nullptr;

    m_CurrentSceneType = SceneType::Title;

    m_EnterPressed = false;
}

SceneManager::~SceneManager()
{
}

Scene* SceneManager::GetCurrentScene()
{
    return m_CurrentScene;
}

void SceneManager::Update(float deltaTime)
{
    if (m_CurrentScene)
    {
        m_CurrentScene->Update(deltaTime);
    }

	// CurrentSceneType이 Title일 때 Enter 키를 누르면 Main Scene으로 전환
    bool enterDown =
        GetAsyncKeyState(VK_RETURN) & 0x8000;

    if (enterDown && !m_EnterPressed)
    {
        if (m_CurrentSceneType == SceneType::Title)
        {
            LoadScene(SceneType::Sakura);
        }
    }

    m_EnterPressed = enterDown;
}

bool SceneManager::Render(
    D3DClass* d3d,
    ID3D11DeviceContext* deviceContext,
    ShaderManager* shaderManager,
    DirectX::XMMATRIX projectionMatrix,
    DirectX::XMMATRIX orthoMatrix)
{
    if (!m_CurrentScene)
    {
        return true;
    }

    return m_CurrentScene->Render(
        d3d,
        deviceContext,
        shaderManager,
        projectionMatrix,
		orthoMatrix
    );
}

bool SceneManager::RenderWithCamera(
    D3DClass* d3d,
    ID3D11DeviceContext* deviceContext,
    ShaderManager* shaderManager,
    const CameraData& camera,
    const DirectX::XMMATRIX& orthoMatrix)
{
    if (!m_CurrentScene)
    {
        return true;
    }

    return m_CurrentScene->RenderWithCamera(
        d3d,
        deviceContext,
        shaderManager,
        camera,
        orthoMatrix
    );
}

bool SceneManager::Initialize(
    ResourceManager* resourceManager)
{
    m_ResourceManager = resourceManager;
	
    LoadScene(SceneType::Title);
    //LoadScene(SceneType::Main);
    //LoadScene(SceneType::Sakura);

    return true;
}

void SceneManager::LoadScene(SceneType type)
{
    if (m_CurrentScene)
    {
        delete m_CurrentScene;
        m_CurrentScene = nullptr;
    }

    switch (type)
    {
    case SceneType::Title:
        m_CurrentScene = new TitleScene;
        break;

    case SceneType::Main:
        m_CurrentScene = new MainScene;
        break;

	case SceneType::Sakura:
        m_CurrentScene = new SakuraScene;
		break;
    
    }

    m_CurrentSceneType = type;
    m_LoadCount++;

    if (m_CurrentScene)
    {
        m_CurrentScene->Initialize(m_ResourceManager);
    }
}

void SceneManager::Shutdown()
{
    if (m_CurrentScene)
    {
        delete m_CurrentScene;
        m_CurrentScene = nullptr;
    }

    m_ResourceManager = nullptr;
}

bool SceneManager::IsTitleScene() const
{
    return m_CurrentSceneType == SceneType::Title;
}