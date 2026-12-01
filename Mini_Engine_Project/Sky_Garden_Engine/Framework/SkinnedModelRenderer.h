#pragma once

// =====================================================
// SkinnedModelRenderer
// SkinnedModelClass를 SkinnedShaderClass로 그리는 Renderer 컴포넌트
// 1단계(T포즈): 본 행렬 = 전부 Identity → 바인드 포즈(T포즈) 그대로 출력
// =====================================================

#include "Renderer.h"
#include <vector>
#include <DirectXMath.h>

class SkinnedModelClass;
class Material;

class SkinnedModelRenderer : public Renderer
{
public:
    // model 소유권은 이 Renderer가 가짐 (소멸자에서 해제)
    SkinnedModelRenderer(
        GameObject* ownerObject,
        SkinnedModelClass* model,
        Material* material
    );

    virtual ~SkinnedModelRenderer();

    bool Render(const RenderContext& context) override;
    int GetPolygonCount() const override;

    SkinnedModelClass* GetModel() const { return m_Model; }

private:
    SkinnedModelClass* m_Model;
    Material* m_Material;

    // 메쉬 하나 분량의 본 행렬 (Transpose 된 상태로 셰이더에 전달)
    std::vector<DirectX::XMFLOAT4X4> m_BonePalette;
};
