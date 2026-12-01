#include "SkinnedModelRenderer.h"

#include "GameObject.h"
#include "SkinnedModelClass.h"
#include "SkinnedShaderClass.h"
#include "ShaderManager.h"
#include "Material.h"
#include "Animator.h"

using namespace DirectX;

SkinnedModelRenderer::SkinnedModelRenderer(
    GameObject* ownerObject,
    SkinnedModelClass* model,
    Material* material)
    : Renderer(ownerObject),
    m_Model(model),
    m_Material(material)
{
}

SkinnedModelRenderer::~SkinnedModelRenderer()
{
    if (m_Model)
    {
        m_Model->Shutdown();
        delete m_Model;
        m_Model = nullptr;
    }
}

int SkinnedModelRenderer::GetPolygonCount() const
{
    return m_Model ? m_Model->GetPolygonCount() : 0;
}

bool SkinnedModelRenderer::Render(const RenderContext& context)
{
    if (!m_Model || !m_Material)
        return false;

    SkinnedShaderClass* shader = context.shaderManager->GetSkinnedShader();
    ID3D11ShaderResourceView* texture = m_Material->GetDiffuseTexture();

    if (!shader || !texture)
        return false;

    // 모델 정면이 로컬 -Z라서 그리기 전에 Y축 180도 돌려 +Z를 정면으로 맞춤
    XMMATRIX worldMatrix =
        XMMatrixRotationY(XM_PI) *
        gameObject->transform.GetWorldMatrix();

    // =================================================
    // 조명 값 (ModelRenderer의 Phong 경로와 같은 값)
    // Unlit이면 광원 0 + ambient 1 → 텍스처 색 그대로
    // =================================================
    static const LightData noLight = {};

    const bool useLighting =
        (m_Material->GetLightingModel() == LightingModel::Phong);

    const LightData& lightData =
        useLighting ? context.lightData : noLight;

    XMFLOAT4 ambientColor =
        useLighting ? context.ambientColor : XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);

    XMFLOAT4 specularColor =
        useLighting ? m_Material->GetSpecularColor() : XMFLOAT4(0.0f, 0.0f, 0.0f, 1.0f);

    float specularPower = m_Material->GetSpecularPower();

    XMFLOAT4 emissiveColor = m_Material->GetEmissiveColor();
    float emissiveIntensity =
        useLighting ? m_Material->GetEmissiveIntensity() : 0.0f;

    // 정점 / 인덱스 버퍼 바인딩
    m_Model->Render(context.deviceContext);

	// 애니메이션이 적용되는지 확인
    Animator* animator = gameObject->GetComponent<Animator>();
    bool useAnimation = (animator && animator->HasPose());

    for (const SkinnedSubMesh& mesh : m_Model->GetMeshes())
    {
        size_t boneCount = mesh.bones.empty() ? 1 : mesh.bones.size();
        m_BonePalette.resize(boneCount);

        for (size_t i = 0; i < boneCount; i++)
        {
            XMMATRIX boneMatrix = XMMatrixIdentity();

            if (useAnimation && !mesh.bones.empty())
            {
                const SkinnedBone& bone = mesh.bones[i];

                // 최종 뼈 행렬 = offsetTM * 뼈의 현재 worldTM
                boneMatrix =
                    XMLoadFloat4x4(&bone.offsetTM) *
                    animator->GetWorldTM(bone.nodeIndex);
            }

            // 셰이더로 넘기기 전에 Transpose (다른 행렬들과 동일)
            XMStoreFloat4x4(&m_BonePalette[i], XMMatrixTranspose(boneMatrix));
        }

        shader->Render(
            context.deviceContext,
            mesh.indexCount,
            mesh.startIndex,
            mesh.baseVertex,
            worldMatrix,
            context.viewMatrix,
            context.projectionMatrix,
            texture,
            m_BonePalette.data(),
            (int)m_BonePalette.size(),

            // Phong 조명
            context.cameraPosition,
            ambientColor,
            specularColor,
            specularPower,
            emissiveColor,
            emissiveIntensity,
            lightData
        );
    }

    return true;
}
