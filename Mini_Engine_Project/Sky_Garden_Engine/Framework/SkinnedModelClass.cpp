#include "SkinnedModelClass.h"
#include "SkinnedFbxLoader.h"

SkinnedModelClass::SkinnedModelClass()
{
}

SkinnedModelClass::~SkinnedModelClass()
{
    Shutdown();
}

bool SkinnedModelClass::Initialize(ID3D11Device* device, const WCHAR* fbxFilename)
{
    SkinnedFbxLoader loader;

    if (!loader.Load(fbxFilename, m_Data))
    {
        return false;
    }

    // 정점 버퍼
    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.Usage = D3D11_USAGE_DEFAULT;
    vbDesc.ByteWidth = sizeof(SkinnedVertex) * (UINT)m_Data.vertices.size();
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vbData = {};
    vbData.pSysMem = m_Data.vertices.data();

    if (FAILED(device->CreateBuffer(&vbDesc, &vbData, &m_VertexBuffer)))
    {
        return false;
    }

    // 인덱스 버퍼 (32bit)
    D3D11_BUFFER_DESC ibDesc = {};
    ibDesc.Usage = D3D11_USAGE_DEFAULT;
    ibDesc.ByteWidth = sizeof(unsigned long) * (UINT)m_Data.indices.size();
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData = {};
    ibData.pSysMem = m_Data.indices.data();

    if (FAILED(device->CreateBuffer(&ibDesc, &ibData, &m_IndexBuffer)))
    {
        return false;
    }

    return true;
}

void SkinnedModelClass::Shutdown()
{
    if (m_IndexBuffer)
    {
        m_IndexBuffer->Release();
        m_IndexBuffer = nullptr;
    }

    if (m_VertexBuffer)
    {
        m_VertexBuffer->Release();
        m_VertexBuffer = nullptr;
    }
}

void SkinnedModelClass::Render(ID3D11DeviceContext* deviceContext)
{
    UINT stride = sizeof(SkinnedVertex);
    UINT offset = 0;

    deviceContext->IASetVertexBuffers(0, 1, &m_VertexBuffer, &stride, &offset);
    deviceContext->IASetIndexBuffer(m_IndexBuffer, DXGI_FORMAT_R32_UINT, 0);
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}
