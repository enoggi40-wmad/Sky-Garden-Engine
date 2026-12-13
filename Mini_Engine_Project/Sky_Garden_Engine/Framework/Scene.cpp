#include "Scene.h"

#include "GameObject.h"
#include "ModelRenderer.h"
#include "textureshaderclass.h"
#include "modelclass.h"
#include "ResourceManager.h"

#include "Rotator.h"
#include "Orbiter.h"
#include "Floater.h"
#include "CameraComponent.h"
#include "Renderer.h"
#include "RendererManager.h"
#include "Transform.h"
#include "Material.h"
#include <memory>

#include "Light.h"
#include "Physics.h"
#include "Collider.h"

#include <algorithm>

//
Scene::Scene()
{
    m_ActiveCamera = nullptr;

    m_RendererManager = new RendererManager;

    m_LightManager = new LightManager;

    m_Physics = new Physics;
}

Scene::~Scene()
{
    // GameObject를 먼저 지운다
    // GameObject 소멸자가 OnComponentRemoved()를 부르므로
    // 매니저들은 그때까지 살아 있어야 함
    for (GameObject* gameObject : gameObjects)
    {
        delete gameObject;
    }

    gameObjects.clear();

    // RendererManager는 Renderer를 소유하지 않음 (목록만)
    delete m_RendererManager;
    m_RendererManager = nullptr;

    delete m_LightManager;
    m_LightManager = nullptr;

    delete m_Physics;
    m_Physics = nullptr;
}


void Scene::AddGameObject(GameObject* gameObject)
{
    if (!gameObject)
        return;

    // 다른 Scene에 속하거나 이미 등록된 객체 방지
    if (gameObject->m_Scene)
        return;

    gameObjects.push_back(gameObject);

    gameObject->m_Scene = this;

    // 이미 추가되어 있던 Light 컴포넌트 등록
    for (Component* component : gameObject->components)
    {
        OnComponentAdded(component);
    }
}

void Scene::DestroyGameObject(GameObject* gameObject)
{
    if (!gameObject || gameObject->m_Scene != this)
        return;

    // 자식부터 삭제 (Unity처럼 부모를 지우면 자식도 같이)
    // 복사본으로 도는 이유: 자식이 지워질 때 m_Children에서 자기를 빼므로 원본이 바뀜
    std::vector<GameObject*> children = gameObject->m_Children;

    for (GameObject* child : children)
    {
        DestroyGameObject(child);
    }

    // 씬 목록에서 빼기
    gameObjects.erase(
        std::remove(gameObjects.begin(), gameObjects.end(), gameObject),
        gameObjects.end());

    // 소멸자가 부모 연결 해제 + 컴포넌트마다 OnComponentRemoved (6단계)
    delete gameObject;
}


void Scene::SetRendererTransparent(Renderer* renderer, bool transparent)
{
    if (!renderer)
        return;

    // 목록은 등록 순간의 IsTransparent()로 정해지므로
    // 빼고 -> 값 바꾸고 -> 다시 넣어야 새 목록으로 들어감
    m_RendererManager->UnregisterRenderer(renderer);
    renderer->SetTransparent(transparent);
    m_RendererManager->AddRenderer(renderer);
}




void Scene::OnComponentAdded(Component* component)
{
	// Renderer 등록
    Renderer* renderer = dynamic_cast<Renderer*>(component);

    if (renderer)
    {
        m_RendererManager->AddRenderer(renderer);
    }

	// Light 등록
    Light* light = dynamic_cast<Light*>(component);

    if (light)
    {
        m_LightManager->RegisterLight(light);
    }

    // Collider (GroundCollider 등) 등록
    Collider* collider = dynamic_cast<Collider*>(component);

    if (collider)
    {
        m_Physics->RegisterCollider(collider);
    }
}


void Scene::OnComponentRemoved(Component* component)
{
    // 활성 카메라가 지워지면 해제 (안 하면 dangling)
    if (m_ActiveCamera && component == m_ActiveCamera)
    {
        m_ActiveCamera = nullptr;
    }

    Renderer* renderer = dynamic_cast<Renderer*>(component);

    if (renderer)
    {
        m_RendererManager->UnregisterRenderer(renderer);
    }


    Light* light = dynamic_cast<Light*>(component);

    if (light)
    {
        m_LightManager->UnregisterLight(light);
    }

    Collider* collider = dynamic_cast<Collider*>(component);

    if (collider)
    {
        m_Physics->UnregisterCollider(collider);
    }
}


Material* Scene::CreateMaterial()
{
    m_Materials.push_back(std::make_unique<Material>());

    return m_Materials.back().get();
}

void Scene::Update(float deltaTime)
{
    for (GameObject* gameObject : gameObjects)
    {
        gameObject->Update(deltaTime);
    }
}


bool Scene::GetActiveCameraData(
    const XMMATRIX& projectionMatrix,
    CameraData& outCamera) const
{
    // 기본값: 원점에서 +Z를 봄
    outCamera.viewMatrix = XMMatrixIdentity();
    outCamera.projectionMatrix = projectionMatrix;
    outCamera.position = { 0.0f, 0.0f, 0.0f };
    outCamera.forward = { 0.0f, 0.0f, 1.0f };

    if (!m_ActiveCamera)
        return false;

    const Transform& transform = m_ActiveCamera->GetTransform();

    XMFLOAT3 cameraPosition = transform.GetWorldPosition();
    XMFLOAT4 cameraRotation = transform.GetWorldRotation();

    XMVECTOR position = XMLoadFloat3(&cameraPosition);
    XMVECTOR rotation = XMLoadFloat4(&cameraRotation);

    // 카메라 기본 전방(+Z), 위쪽(+Y)을 회전
    XMVECTOR forward = XMVector3Rotate(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR up = XMVector3Rotate(XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), rotation);

    outCamera.viewMatrix = XMMatrixLookToLH(position, forward, up);
    outCamera.position = cameraPosition;
    XMStoreFloat3(&outCamera.forward, forward);

    return true;
}


// 기존 방식: 활성 카메라로 그리기 (Game 창, PA3)
bool Scene::Render(
    D3DClass* d3d,
    ID3D11DeviceContext* deviceContext,
    ShaderManager* shaderManager,
    XMMATRIX projectionMatrix,
    XMMATRIX orthoMatrix)
{
    CameraData camera;
    GetActiveCameraData(projectionMatrix, camera);

    return RenderWithCamera(d3d, deviceContext, shaderManager, camera, orthoMatrix);
}


// 카메라를 밖에서 받아서 그리기 (Scene 창)
bool Scene::RenderWithCamera(
    D3DClass* d3d,
    ID3D11DeviceContext* deviceContext,
    ShaderManager* shaderManager,
    const CameraData& camera,
    const XMMATRIX& orthoMatrix)
{
    return m_RendererManager->Render(
        d3d,
        deviceContext,
        shaderManager,
        camera.viewMatrix,
        camera.projectionMatrix,
        orthoMatrix,
        camera.position,
        m_LightManager->GetLightData(),
        m_AmbientColor
    );
}


void Scene::InitializeAssignment(ResourceManager* resourceManager)
{
    // 아직 아무 GameObject도 생성하지 않음
}

void Scene::Initialize(ResourceManager* resourceManager)
{
    
}

void Scene::SetActiveCamera(CameraComponent* camera)
{
    // 기존 카메라 비활성화
    if (m_ActiveCamera)
    {
        m_ActiveCamera->SetActive(false);
    }

    // 새로운 카메라 지정
    m_ActiveCamera = camera;

    // 새로운 카메라 활성화
    if (m_ActiveCamera)
    {
        m_ActiveCamera->SetActive(true);
    }
}

int Scene::GetObjectCount() const
{
    return static_cast<int>(gameObjects.size());
}


int Scene::GetPolygonCount() const
{
    if (!m_RendererManager)
        return 0;

    return m_RendererManager->GetPolygonCount();
}