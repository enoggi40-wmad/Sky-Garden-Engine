#include "RenderTexture.h"

RenderTexture::RenderTexture()
{
}

RenderTexture::~RenderTexture()
{
    Shutdown();
}

bool RenderTexture::Initialize(ID3D11Device* device, int width, int height)
{
    Shutdown();

    m_Width = width;
    m_Height = height;

    // 1. 색 텍스처: 그리기(RENDER_TARGET) + 읽기(SHADER_RESOURCE) 둘 다 가능하게
    D3D11_TEXTURE2D_DESC textureDesc = {};
    textureDesc.Width = width;
    textureDesc.Height = height;
    textureDesc.MipLevels = 1;
    textureDesc.ArraySize = 1;
    textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;   // 백버퍼와 같은 포맷
    textureDesc.SampleDesc.Count = 1;
    textureDesc.Usage = D3D11_USAGE_DEFAULT;
    textureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

    if (FAILED(device->CreateTexture2D(&textureDesc, nullptr, &m_Texture)))
        return false;

    // 2. 쓰기용 손잡이
    if (FAILED(device->CreateRenderTargetView(m_Texture, nullptr, &m_RenderTargetView)))
        return false;

    // 3. 읽기용 손잡이
    if (FAILED(device->CreateShaderResourceView(m_Texture, nullptr, &m_ShaderResourceView)))
        return false;

    // 4. 깊이 버퍼: 3D라 앞뒤 가리기용 깊이가 따로 필요 (D3DClass와 같은 포맷)
    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = width;
    depthDesc.Height = height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;

    if (FAILED(device->CreateTexture2D(&depthDesc, nullptr, &m_DepthTexture)))
        return false;

    if (FAILED(device->CreateDepthStencilView(m_DepthTexture, nullptr, &m_DepthStencilView)))
        return false;

    // 5. 뷰포트: 텍스처 전체
    m_Viewport.TopLeftX = 0.0f;
    m_Viewport.TopLeftY = 0.0f;
    m_Viewport.Width = static_cast<float>(width);
    m_Viewport.Height = static_cast<float>(height);
    m_Viewport.MinDepth = 0.0f;
    m_Viewport.MaxDepth = 1.0f;

    return true;
}

void RenderTexture::Shutdown()
{
    if (m_DepthStencilView) { m_DepthStencilView->Release(); m_DepthStencilView = nullptr; }
    if (m_DepthTexture) { m_DepthTexture->Release(); m_DepthTexture = nullptr; }
    if (m_ShaderResourceView) { m_ShaderResourceView->Release(); m_ShaderResourceView = nullptr; }
    if (m_RenderTargetView) { m_RenderTargetView->Release(); m_RenderTargetView = nullptr; }
    if (m_Texture) { m_Texture->Release(); m_Texture = nullptr; }
}

void RenderTexture::SetRenderTarget(ID3D11DeviceContext* deviceContext)
{
    deviceContext->OMSetRenderTargets(1, &m_RenderTargetView, m_DepthStencilView);
    deviceContext->RSSetViewports(1, &m_Viewport);
}

void RenderTexture::Clear(ID3D11DeviceContext* deviceContext, float red, float green, float blue, float alpha)
{
    float color[4] = { red, green, blue, alpha };

    deviceContext->ClearRenderTargetView(m_RenderTargetView, color);
    deviceContext->ClearDepthStencilView(m_DepthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}