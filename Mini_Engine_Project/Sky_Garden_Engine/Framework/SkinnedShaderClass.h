#pragma once

// =====================================================
// SkinnedShaderClass
// skinnedShader.hlsl 사용 (본 행렬 + Phong 조명)
// 조명 버퍼는 PhongShaderClass와 같은 슬롯을 사용
//
// VS b0 : MatrixBuffer
// VS b1 : BoneBuffer
// VS b2 : CameraBuffer
// PS b0 : LightBuffer     (Material 조명 속성)
// PS b1 : LightDataBuffer (Scene 광원)
// =====================================================

#include <d3d11.h>
#include <directxmath.h>
#include <d3dcompiler.h>
#include <vector>

#include "SkinnedMeshData.h"
#include "LightData.h"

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

    // VS b2 : PhongShaderClass::CameraBufferType과 같은 형식
    struct CameraBufferType
    {
        XMFLOAT3 cameraPosition;
        float padding;
    };

    // PS b0 : PhongShaderClass::LightBufferType과 같은 형식
    struct LightBufferType
    {
        XMFLOAT4 ambientColor;
        XMFLOAT4 specularColor;

        float specularPower;
        float padding[3];

        XMFLOAT4 emissiveColor;

        float emissiveIntensity;
        float emissivePadding[3];
    };

    // PS b3 : Ambient / Diffuse / Specular ON/OFF
    struct LightingToggleBufferType
    {
        int useAmbient;
        int useDiffuse;
        int useSpecular;
        int padding;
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
        int boneCount,

        // Phong 조명
        const XMFLOAT3& cameraPosition,
        const XMFLOAT4& ambientColor,
        const XMFLOAT4& specularColor,
        float specularPower,
        const XMFLOAT4& emissiveColor,
        float emissiveIntensity,
        const LightData& lightData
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
    ID3D11Buffer* m_CameraBuffer = nullptr;
    ID3D11Buffer* m_LightBuffer = nullptr;
    ID3D11Buffer* m_LightDataBuffer = nullptr;

    ID3D11Buffer* m_LightingToggleBuffer = nullptr;

    ID3D11SamplerState* m_SampleState = nullptr;
};
