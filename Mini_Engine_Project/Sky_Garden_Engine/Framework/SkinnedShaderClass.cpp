#include "SkinnedShaderClass.h"

#include <fstream>

SkinnedShaderClass::SkinnedShaderClass()
{
}

SkinnedShaderClass::~SkinnedShaderClass()
{
}

bool SkinnedShaderClass::Initialize(ID3D11Device* device, HWND hwnd)
{
    return InitializeShader(device, hwnd, L"./data/skinnedShader.hlsl");
}

bool SkinnedShaderClass::InitializeShader(ID3D11Device* device, HWND hwnd, const WCHAR* fileName)
{
    HRESULT result;
    ID3D10Blob* errorMessage = nullptr;
    ID3D10Blob* vertexShaderBuffer = nullptr;
    ID3D10Blob* pixelShaderBuffer = nullptr;

    // Vertex Shader 컴파일
    result = D3DCompileFromFile(fileName, NULL, NULL, "SkinnedVertexShader", "vs_5_0",
        D3D10_SHADER_ENABLE_STRICTNESS, 0, &vertexShaderBuffer, &errorMessage);
    if (FAILED(result))
    {
        if (errorMessage) OutputShaderErrorMessage(errorMessage, hwnd, fileName);
        else MessageBox(hwnd, fileName, L"Missing Shader File", MB_OK);
        return false;
    }

    // Pixel Shader 컴파일
    result = D3DCompileFromFile(fileName, NULL, NULL, "SkinnedPixelShader", "ps_5_0",
        D3D10_SHADER_ENABLE_STRICTNESS, 0, &pixelShaderBuffer, &errorMessage);
    if (FAILED(result))
    {
        if (errorMessage) OutputShaderErrorMessage(errorMessage, hwnd, fileName);
        else MessageBox(hwnd, fileName, L"Missing Shader File", MB_OK);
        vertexShaderBuffer->Release();
        return false;
    }

    result = device->CreateVertexShader(vertexShaderBuffer->GetBufferPointer(),
        vertexShaderBuffer->GetBufferSize(), NULL, &m_VertexShader);
    if (FAILED(result)) return false;

    result = device->CreatePixelShader(pixelShaderBuffer->GetBufferPointer(),
        pixelShaderBuffer->GetBufferSize(), NULL, &m_PixelShader);
    if (FAILED(result)) return false;

    // 입력 레이아웃 : SkinnedVertex와 순서/형식이 같아야 함
    D3D11_INPUT_ELEMENT_DESC layout[] =
    {
        { "POSITION",     0, DXGI_FORMAT_R32G32B32_FLOAT,    0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD",     0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",       0, DXGI_FORMAT_R32G32B32_FLOAT,    0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDINDICES", 0, DXGI_FORMAT_R32G32B32A32_UINT,  0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "BLENDWEIGHT",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT, D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };

    result = device->CreateInputLayout(layout, ARRAYSIZE(layout),
        vertexShaderBuffer->GetBufferPointer(), vertexShaderBuffer->GetBufferSize(), &m_Layout);

    vertexShaderBuffer->Release();
    pixelShaderBuffer->Release();

    if (FAILED(result)) return false;

    // 행렬 상수 버퍼 (b0)
    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.ByteWidth = sizeof(MatrixBufferType);
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

    if (FAILED(device->CreateBuffer(&desc, NULL, &m_MatrixBuffer))) return false;

    // 본 상수 버퍼 (b1)
    desc.ByteWidth = sizeof(BoneBufferType);

    if (FAILED(device->CreateBuffer(&desc, NULL, &m_BoneBuffer))) return false;

    // 샘플러
    D3D11_SAMPLER_DESC samplerDesc = {};
    samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    samplerDesc.MaxAnisotropy = 1;
    samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
    samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

    if (FAILED(device->CreateSamplerState(&samplerDesc, &m_SampleState))) return false;

    return true;
}

void SkinnedShaderClass::Shutdown()
{
    if (m_SampleState) { m_SampleState->Release();  m_SampleState = nullptr; }
    if (m_BoneBuffer) { m_BoneBuffer->Release();   m_BoneBuffer = nullptr; }
    if (m_MatrixBuffer) { m_MatrixBuffer->Release(); m_MatrixBuffer = nullptr; }
    if (m_Layout) { m_Layout->Release();       m_Layout = nullptr; }
    if (m_PixelShader) { m_PixelShader->Release();  m_PixelShader = nullptr; }
    if (m_VertexShader) { m_VertexShader->Release(); m_VertexShader = nullptr; }
}

bool SkinnedShaderClass::Render(
    ID3D11DeviceContext* deviceContext,
    unsigned int indexCount,
    unsigned int startIndex,
    int baseVertex,
    const XMMATRIX& worldMatrix,
    const XMMATRIX& viewMatrix,
    const XMMATRIX& projectionMatrix,
    ID3D11ShaderResourceView* texture,
    const XMFLOAT4X4* boneMatrices,
    int boneCount)
{
    D3D11_MAPPED_SUBRESOURCE mapped;

    // ---- b0 : World / View / Projection ----
    if (FAILED(deviceContext->Map(m_MatrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        return false;

    MatrixBufferType* matrixData = (MatrixBufferType*)mapped.pData;
    matrixData->world = XMMatrixTranspose(worldMatrix);
    matrixData->view = XMMatrixTranspose(viewMatrix);
    matrixData->projection = XMMatrixTranspose(projectionMatrix);

    deviceContext->Unmap(m_MatrixBuffer, 0);

    // ---- b1 : Bone Matrices ----
    if (FAILED(deviceContext->Map(m_BoneBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        return false;

    BoneBufferType* boneData = (BoneBufferType*)mapped.pData;

    for (int i = 0; i < MAX_SKIN_BONES; i++)
    {
        if (boneMatrices && i < boneCount)
            boneData->bones[i] = XMLoadFloat4x4(&boneMatrices[i]);
        else
            boneData->bones[i] = XMMatrixIdentity();
    }

    deviceContext->Unmap(m_BoneBuffer, 0);

    ID3D11Buffer* buffers[2] = { m_MatrixBuffer, m_BoneBuffer };
    deviceContext->VSSetConstantBuffers(0, 2, buffers);

    // ---- Texture / Shader ----
    deviceContext->PSSetShaderResources(0, 1, &texture);

    deviceContext->IASetInputLayout(m_Layout);
    deviceContext->VSSetShader(m_VertexShader, NULL, 0);
    deviceContext->PSSetShader(m_PixelShader, NULL, 0);
    deviceContext->PSSetSamplers(0, 1, &m_SampleState);

    deviceContext->DrawIndexed(indexCount, startIndex, baseVertex);

    return true;
}

void SkinnedShaderClass::OutputShaderErrorMessage(ID3D10Blob* errorMessage, HWND hwnd, const WCHAR* fileName)
{
    std::ofstream fout("shader-error.txt");
    fout.write((char*)errorMessage->GetBufferPointer(), errorMessage->GetBufferSize());
    fout.close();

    errorMessage->Release();

    MessageBox(hwnd, L"Error compiling shader.  Check shader-error.txt for message.", fileName, MB_OK);
}
