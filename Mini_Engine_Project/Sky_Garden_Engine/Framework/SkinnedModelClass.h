#pragma once

// =====================================================
// SkinnedModelClass
// 스키닝 정점 버퍼 / 인덱스 버퍼 + 노드, 메쉬 정보 보관
// (기존 ModelClass는 건드리지 않고 따로 만든 클래스)
// =====================================================

#include <d3d11.h>
#include "SkinnedMeshData.h"

class SkinnedModelClass
{
public:
    SkinnedModelClass();
    ~SkinnedModelClass();

    bool Initialize(ID3D11Device* device, const WCHAR* fbxFilename);
    void Shutdown();

    // 정점 / 인덱스 버퍼를 IA 단계에 바인딩
    void Render(ID3D11DeviceContext* deviceContext);

    const std::vector<SkinnedSubMesh>& GetMeshes() const { return m_Data.meshes; }
    std::vector<SkinnedNode>& GetNodes() { return m_Data.nodes; }

    int GetPolygonCount() const { return (int)m_Data.indices.size() / 3; }

private:
    SkinnedModelData m_Data;

    ID3D11Buffer* m_VertexBuffer = nullptr;
    ID3D11Buffer* m_IndexBuffer = nullptr;
};
