// =====================================================
// skinnedShader.hlsl
// Skinned (4 bones / vertex) + unlit texture
// Step 1 (T-pose): all bone matrices are identity
// =====================================================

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
    float4 position : SV_POSITION;
    float2 tex      : TEXCOORD0;
    float3 normal   : NORMAL;
};

PixelInputType SkinnedVertexShader(VertexInputType input)
{
    PixelInputType output;

    // last weight = 1 - (x + y + z)  (same as professor's skinShader)
    float lastWeight = 1.0f - input.boneWeight.x - input.boneWeight.y - input.boneWeight.z;

    matrix skin =
          boneMatrices[input.boneIndex.x] * input.boneWeight.x
        + boneMatrices[input.boneIndex.y] * input.boneWeight.y
        + boneMatrices[input.boneIndex.z] * input.boneWeight.z
        + boneMatrices[input.boneIndex.w] * lastWeight;

    float4 skinnedPos = mul(float4(input.position, 1.0f), skin);
    float3 skinnedNormal = mul(input.normal, (float3x3)skin);

    output.position = mul(skinnedPos, worldMatrix);
    output.position = mul(output.position, viewMatrix);
    output.position = mul(output.position, projectionMatrix);

    output.tex = input.tex;
    output.normal = normalize(mul(skinnedNormal, (float3x3)worldMatrix));

    return output;
}

float4 SkinnedPixelShader(PixelInputType input) : SV_TARGET
{
    return shaderTexture.Sample(SampleType, input.tex);
}
