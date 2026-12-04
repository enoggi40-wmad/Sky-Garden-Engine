#pragma once

#include <d3d11.h>

// =====================================================
// RenderTexture
// 화면(백버퍼) 대신 그림을 그릴 수 있는 텍스처
// - 색 텍스처 + RTV(쓰기용) + SRV(읽기용) + 깊이 버퍼
// - 엔진 공용 리소스: 에디터 창, 미니맵, 그림자맵 등에 재사용 가능
// =====================================================
class RenderTexture
{
public:
    RenderTexture();
    ~RenderTexture();

    bool Initialize(ID3D11Device* device, int width, int height);
    void Shutdown();

    // 이제부터 이 텍스처에 그리도록 설정 (뷰포트도 텍스처 크기로)
    void SetRenderTarget(ID3D11DeviceContext* deviceContext);

    // 색 + 깊이 지우기
    void Clear(ID3D11DeviceContext* deviceContext, float red, float green, float blue, float alpha);

    // 다른 곳(ImGui 등)에서 텍스처로 읽을 때 사용
    ID3D11ShaderResourceView* GetShaderResourceView() const { return m_ShaderResourceView; }

    int GetWidth() const { return m_Width; }
    int GetHeight() const { return m_Height; }

private:
    ID3D11Texture2D* m_Texture = nullptr;
    ID3D11RenderTargetView* m_RenderTargetView = nullptr;
    ID3D11ShaderResourceView* m_ShaderResourceView = nullptr;

    ID3D11Texture2D* m_DepthTexture = nullptr;
    ID3D11DepthStencilView* m_DepthStencilView = nullptr;

    D3D11_VIEWPORT m_Viewport = {};

    int m_Width = 0;
    int m_Height = 0;
};