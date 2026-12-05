#pragma once

#include <DirectXMath.h>
#include "CameraData.h"

class Scene;
class ShaderManager;
class ResourceManager;
struct ID3D11DeviceContext;
class D3DClass;

enum class SceneType
{
	Title,
	Main,
	Sakura,
	//Test,
	// 다른 Scene 타입 추가 가능
};

class SceneManager
{
public:
	SceneManager();
	~SceneManager();

	bool Initialize(ResourceManager* resourceManager);
		
	Scene* GetCurrentScene();
	void Update(float deltaTime);

	bool Render(
		D3DClass* d3d,
		ID3D11DeviceContext* deviceContext,
		ShaderManager* shaderManager,
		DirectX::XMMATRIX projectionMatrix,
		DirectX::XMMATRIX orthoMatrix
	);

	// 에디터 카메라처럼 카메라를 밖에서 받아서 그리기
	bool RenderWithCamera(
		D3DClass* d3d,
		ID3D11DeviceContext* deviceContext,
		ShaderManager* shaderManager,
		const CameraData& camera,
		const DirectX::XMMATRIX& orthoMatrix
	);

	void LoadScene(SceneType type);
	void Shutdown();

	bool IsTitleScene() const;

	// 에디터가 지금 열린 씬 종류를 확인할 때 사용
	SceneType GetCurrentSceneType() const { return m_CurrentSceneType; }


	// LoadScene 할 때마다 1 증가. 에디터가 "씬이 바뀌었나" 확인할 때 사용
	// (Scene 주소 비교는 새 씬이 같은 주소에 만들어질 수 있어서 안 됨)
	unsigned int GetLoadCount() const { return m_LoadCount; }
	

private:
	Scene* m_CurrentScene;
	ResourceManager* m_ResourceManager;

	SceneType m_CurrentSceneType;

	bool m_EnterPressed;
	unsigned int m_LoadCount = 0;
};