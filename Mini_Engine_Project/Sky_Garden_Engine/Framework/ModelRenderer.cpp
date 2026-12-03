
#include "ModelRenderer.h"

#include "GameObject.h"
#include "modelclass.h"
#include "textureshaderclass.h"
#include "PhongShaderClass.h"
#include "ShaderManager.h"
#include "Material.h"
#include "RenderSettings.h"

using namespace DirectX;

// =====================================================
// Constructor
// =====================================================

ModelRenderer::ModelRenderer(
    GameObject* ownerObject,
    ModelClass* model,
    Material* material)
    : Renderer(ownerObject),
    m_Model(model),
    m_Material(material),
    m_LightingModel(LightingModel::Unlit)
{
}

// =====================================================
// Material
// =====================================================

void ModelRenderer::SetMaterial(Material* material)
{
    m_Material = material;
}

Material* ModelRenderer::GetMaterial() const
{
    return m_Material;
}

// =====================================================
// Model
// =====================================================

ModelClass* ModelRenderer::GetModel() const
{
    return m_Model;
}

// =====================================================
// Shader Type
// =====================================================

void ModelRenderer::SetLightingModel(LightingModel type)
{
    if (m_Material)
    {
        m_Material->SetLightingModel(type);
    }
    else
    {
        m_LightingModel = type;
    }
}

LightingModel ModelRenderer::GetLightingModel() const
{
    if (m_Material)
    {
        return m_Material->GetLightingModel();
    }

    return m_LightingModel;
}

int ModelRenderer::GetPolygonCount() const
{
    if (!m_Model)
        return 0;

    return m_Model->GetPolygonCount();
}

// =====================================================
// Render
// =====================================================

bool ModelRenderer::Render(
    const RenderContext& context)
{
    if (!m_Model || !m_Material)
    {
        return false;
    }

    // =================================================
    // Transform
    // =================================================

    XMMATRIX worldMatrix =
        gameObject->transform.GetWorldMatrix();

    // =================================================
    // Material Textures
    // =================================================

    ID3D11ShaderResourceView* diffuseTexture =
        m_Material->GetDiffuseTexture();

    ID3D11ShaderResourceView* secondTexture =
        m_Material->GetSecondTexture();

    ID3D11ShaderResourceView* alphaMap =
        m_Material->GetAlphaMap();

    // F8 : 노멀맵 OFF면 nullptr을 넘겨서 정점 노멀만 사용
    ID3D11ShaderResourceView* normalMap =
        RenderSettings::useNormalMap ? m_Material->GetNormalMap() : nullptr;

    ID3D11ShaderResourceView* lightMap =
        m_Material->GetLightMap();

    float lightMapIntensity =
        m_Material->GetLightMapIntensity();

    // 기본 텍스처 확인
    if (!diffuseTexture)
    {
        OutputDebugStringA(
            "[ModelRenderer] Diffuse Texture is null\n"
        );

        return false;
    }

    // =================================================
    // Vertex / Index Buffer
    // =================================================

    m_Model->Render(context.deviceContext);

    // =================================================
    // Shader Selection
    // =================================================

    LightingModel lightingModel = GetLightingModel();

    // =================================================
    // Texture Shader (Unlit)
    // =================================================

    if (lightingModel == LightingModel::Unlit)
    {
        auto* shader =
            context.shaderManager->GetTextureShader();

        if (!shader)
        {
            return false;
        }

        return shader->Render(
            context.deviceContext,
            m_Model->GetIndexCount(),
            worldMatrix,
            context.viewMatrix,
            context.projectionMatrix,
            diffuseTexture
        );
    }

    // =================================================
    // Phong Shader (Lit)
    //
    // Diffuse Texture
    // Second Texture
    // Alpha Mapping
    // Normal Mapping
    // Emissive
    // =================================================

    else if (lightingModel == LightingModel::Phong)
    {
        auto* shader =
            context.shaderManager->GetPhongShader();

        if (!shader)
        {
            return false;
        }

        // Scene Lighting
        const LightData& lightData =
            context.lightData;

        XMFLOAT4 ambientColor =
            context.ambientColor;

        // Material Specular
        XMFLOAT4 specularColor =
            m_Material->GetSpecularColor();

        float specularPower =
            m_Material->GetSpecularPower();

        // Material Emissive
        XMFLOAT4 emissiveColor =
            m_Material->GetEmissiveColor();

        float emissiveIntensity =
            m_Material->GetEmissiveIntensity();

        // 통합 Phong Shader
        return shader->Render(
            context.deviceContext,
            m_Model->GetIndexCount(),

            worldMatrix,
            context.viewMatrix,
            context.projectionMatrix,

            // Textures
            diffuseTexture,
            secondTexture,
            alphaMap,
            normalMap,
            lightMap,
            lightMapIntensity,

            // Camera
            context.cameraPosition,

            // Lighting
            ambientColor,
            specularColor,
            specularPower,

            // Emissive
            emissiveColor,
            emissiveIntensity,

            // Scene Lights
            lightData
        );
    }

    return false;
}
