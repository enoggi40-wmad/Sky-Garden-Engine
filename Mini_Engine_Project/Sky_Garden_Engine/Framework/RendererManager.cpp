#include "RendererManager.h"
#include "Renderer.h"
#include "D3DClass.h"
#include <algorithm>
#include "RenderContext.h"
#include "ShaderManager.h"

RendererManager::RendererManager()
{
}

RendererManager::~RendererManager()
{
}

void RendererManager::AddRenderer(Renderer* renderer)
{
    if (!renderer)
    {
        return;
    }

    if (renderer->IsTransparent())
    {
        m_TransparentRenderers.push_back(renderer);
    }
    else
    {
        m_OpaqueRenderers.push_back(renderer);
    }
}

void RendererManager::UnregisterRenderer(Renderer* renderer)
{
    if (!renderer)
    {
        return;
    }

    // 투명 여부가 등록 후 바뀌었을 수 있으니 두 목록 모두에서 제거
    m_OpaqueRenderers.erase(
        std::remove(m_OpaqueRenderers.begin(), m_OpaqueRenderers.end(), renderer),
        m_OpaqueRenderers.end());

    m_TransparentRenderers.erase(
        std::remove(m_TransparentRenderers.begin(), m_TransparentRenderers.end(), renderer),
        m_TransparentRenderers.end());
}

void RendererManager::Clear()
{
    m_OpaqueRenderers.clear();
    m_TransparentRenderers.clear();
}

float RendererManager::GetDistanceSquared(
    const DirectX::XMFLOAT3& a,
    const DirectX::XMFLOAT3& b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;

    return
        dx * dx +
        dy * dy +
        dz * dz;
}

bool RendererManager::Render(
    D3DClass* d3d,
    ID3D11DeviceContext* deviceContext,
    ShaderManager* shaderManager,
    DirectX::XMMATRIX viewMatrix,
    DirectX::XMMATRIX projectionMatrix,
    DirectX::XMMATRIX orthoMatrix,
    DirectX::XMFLOAT3 cameraPosition,
    const LightData& lightData,
    const DirectX::XMFLOAT4& ambientColor)
{
    RenderContext context{};

    context.deviceContext = deviceContext;
    context.shaderManager = shaderManager;

    context.viewMatrix = viewMatrix;
    context.projectionMatrix = projectionMatrix;

    context.cameraPosition = cameraPosition;

	context.orthoMatrix = orthoMatrix;

	context.lightData = lightData;

    context.ambientColor = ambientColor;

    // 불투명 오브젝트 렌더링
    for (Renderer* renderer : m_OpaqueRenderers)
    {
        if (!renderer)
        {
            continue;
        }

        bool result = renderer->Render(context);

        if (!result)
        {
            continue;
        }
    }

    std::sort(
        m_TransparentRenderers.begin(),
        m_TransparentRenderers.end(),

        [this,cameraPosition](Renderer* a, Renderer* b)
        {
            float distanceA =
                GetDistanceSquared(
                    a->GetPosition(),
                    cameraPosition
                );

            float distanceB =
                GetDistanceSquared(
                    b->GetPosition(),
                    cameraPosition
                );

            // 먼 오브젝트가 앞으로 오도록 정렬
            return distanceA > distanceB;
        }
    );

    // 투명 오브젝트 렌더링
    d3d->TurnOnAlphaBlending();

    for (Renderer* renderer : m_TransparentRenderers)
    {
        if (!renderer)
        {
            continue;
        }

        bool result = renderer->Render(context);
            

        if (!result)
        {
            continue;
        }
    }

    // 투명 렌더링 종료
    d3d->TurnOffAlphaBlending();

    return true;
}

int RendererManager::GetPolygonCount() const
{
    int polygonCount = 0;

    // Opaque Renderers
    for (Renderer* renderer : m_OpaqueRenderers)
    {
        if (renderer)
        {
            polygonCount += renderer->GetPolygonCount();
        }
    }

    // Transparent Renderers
    for (Renderer* renderer : m_TransparentRenderers)
    {
        if (renderer)
        {
            polygonCount += renderer->GetPolygonCount();
        }
    }

    return polygonCount;
}