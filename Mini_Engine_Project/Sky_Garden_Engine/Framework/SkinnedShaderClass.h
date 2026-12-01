#pragma once

// =====================================================
// SkinnedShaderClass
// skinnedShader.hlsl 사용 (조명 없는 텍스처 + 본 행렬)
// TextureShaderClass 구조를 그대로 따라 만든 클래스
// =====================================================

#include <d3d11.h>
#include <directxmath.h>
#include <d3dcompiler.h>
#include <vector>

#include "SkinnedMeshData.h"

using namespace DirectX;

class SkinnedShaderClass
{
private:
    struct MatrixBufferType
    {
        XMMATRIX world;
        XMMATRIX view;
        XMMATRIX projection;
    };

    struct BoneBufferType
    {
        XMMATRIX bones[MAX_SKIN_BONES];
    };

public:
    SkinnedShaderClass();
    ~SkinnedShaderClass();

    bool Initialize(ID3D11Device* device, HWND hwnd);
    void Shutdown();

    // boneMatrices : 이미 Transpose 된 본 행렬 배열 (boneCount개)
    bool Render(
        ID3D11DeviceContext* deviceContext,
        unsigned int indexCount,
        unsigned int startIndex,
        int baseVertex,
        const XMMATRIX& worldMatrix,
        const XMMATRIX& viewMatrix,
        const XMMATRIX& projectionMatrix,
        ID3D11ShaderResourceView* texture,
        const XMFLOAT4X4* boneMatrices,
        int boneCount
    );

private:
    bool InitializeShader(ID3D11Device* device, HWND hwnd, const WCHAR* fileName);
    void OutputShaderErrorMessage(ID3D10Blob* errorMessage, HWND hwnd, const WCHAR* fileName);

private:
    ID3D11VertexShader* m_VertexShader = nullptr;
    ID3D11PixelShader* m_PixelShader = nullptr;
    ID3D11InputLayout* m_Layout = nullptr;
    ID3D11Buffer* m_MatrixBuffer = nullptr;
    ID3D11Buffer* m_BoneBuffer = nullptr;
    ID3D11SamplerState* m_SampleState = nullptr;
};
