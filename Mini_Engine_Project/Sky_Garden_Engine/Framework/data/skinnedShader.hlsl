// =====================================================
// skinnedShader.hlsl
// Skinned (4 bones / vertex) + Phong lighting
//
// VS b0 : MatrixBuffer
// VS b1 : BoneBuffer (128)
// VS b2 : CameraBuffer
// PS b0 : LightBuffer      (LightingCommon.hlsli)
// PS b1 : LightDataBuffer  (LightingCommon.hlsli)
// =====================================================

#include "LightingCommon.hlsli"

cbuffer MatrixBuffer : register(b0)
{
    matrix worldMatrix;
    matrix viewMatrix;
    matrix projectionMatrix;
};

cbuffer BoneBuffer : register(b1)
{
    matrix boneMatrices[128];   // must match MAX_SKIN_BONES
};

cbuffer CameraBuffer : register(b2)
{
    float3 cameraPosition;
    float cameraPadding;
};

Texture2D shaderTexture : register(t0);
SamplerState SampleType : register(s0);

struct VertexInputType
{
    float3 position   : POSITION;
    float2 tex        : TEXCOORD0;
    float3 normal     : NORMAL;
    uint4  boneIndex  : BLENDINDICES;
    float4 boneWeight : BLENDWEIGHT;
};

struct PixelInputType
{
    float4 position      : SV_POSITION;
    float2 tex           : TEXCOORD0;
    float3 normal        : NORMAL;
    float3 worldPosition : TEXCOORD1;
    float3 viewDirection : TEXCOORD2;
};

PixelInputType SkinnedVertexShader(VertexInputType input)
{
    PixelInputType output;

    // last weight = 1 - (x + y + z)  (same as professor's skinShader)
    float weights[4] =
    {
        input.boneWeight.x,
        input.boneWeight.y,
        input.boneWeight.z,
        1.0f - input.boneWeight.x - input.boneWeight.y - input.boneWeight.z
    };

    uint indices[4] =
    {
        input.boneIndex.x,
        input.boneIndex.y,
        input.boneIndex.z,
        input.boneIndex.w
    };

    // 뼈마다 위치/노멀을 변환한 뒤 가중치로 섞는다
    float4 localPos = float4(input.position, 1.0f);
    float3 skinnedPos = float3(0.0f, 0.0f, 0.0f);
    float3 skinnedNormal = float3(0.0f, 0.0f, 0.0f);

    [unroll]
    for (int i = 0; i < 4; i++)
    {
        skinnedPos    += mul(localPos, boneMatrices[indices[i]]).xyz * weights[i];
        skinnedNormal += mul(input.normal, (float3x3)boneMatrices[indices[i]]) * weights[i];
    }

    float4 worldPos = mul(float4(skinnedPos, 1.0f), worldMatrix);

    output.position = mul(worldPos, viewMatrix);
    output.position = mul(output.position, projectionMatrix);

    output.tex = input.tex;
    output.normal = normalize(mul(skinnedNormal, (float3x3)worldMatrix));

    // Phong 계산용
    output.worldPosition = worldPos.xyz;
    output.viewDirection = cameraPosition - worldPos.xyz;

    return output;
}

float4 SkinnedPixelShader(PixelInputType input) : SV_TARGET
{
    float4 textureColor = shaderTexture.Sample(SampleType, input.tex);

    float3 normal = normalize(input.normal);
    float3 viewDir = normalize(input.viewDirection);

    // phongShader.hlsl과 같은 공통 Phong 계산
    LightingResult lighting = CalculateLighting(
        input.worldPosition,
        normal,
        viewDir
    );

    return ComposeLitColor(textureColor, lighting);
}
