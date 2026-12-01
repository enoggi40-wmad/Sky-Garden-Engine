
#pragma once

#include <d3d11.h>

#include "textureshaderclass.h"
#include "PhongShaderClass.h"
#include "SkyMapShaderClass.h"
#include "SkinnedShaderClass.h"

class ShaderManager
{
public:
    ShaderManager();
    ~ShaderManager();

    bool Initialize(
        ID3D11Device* device,
        HWND hwnd
    );

    void Shutdown();

    TextureShaderClass* GetTextureShader();
    PhongShaderClass* GetPhongShader();
    SkyMapShaderClass* GetSkyMapShader();
	SkinnedShaderClass* GetSkinnedShader();

private:
    TextureShaderClass* m_TextureShader;
    PhongShaderClass* m_PhongShader;
    SkyMapShaderClass* m_SkyMapShader;
	SkinnedShaderClass* m_SkinnedShader;
};
