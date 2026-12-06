#pragma once

// =====================================================
// Collider
// 모든 충돌체의 부모 클래스 (추상 클래스)
//
// - 모양마다 충돌 계산법이 다르므로 Raycast는 자식이 구현
// - AABB(m_Bounds)는 모든 충돌체 공통
//   Physics가 Raycast 전에 이걸로 먼저 빠르게 거른다
// - Layer : 0 ~ 31 그룹 번호, Raycast의 layerMask로 걸러냄
//
// 자식 : MeshCollider (나중에 BoxCollider, SphereCollider ...)
// =====================================================

#include "Component.h"
#include "CollisionMath.h"
#include "PropertyList.h"

class GameObject;

// 레이어 마스크 : 모든 레이어
static const unsigned int LAYER_MASK_ALL = 0xFFFFFFFFu;

class Collider : public Component
{
public:
    Collider(GameObject* owner)
        : Component(owner)
    {
    }

    virtual ~Collider() = default;

    // 레이가 이 충돌체에 맞으면 true, outHit에 결과를 채움
    // maxDistance 보다 먼 곳은 무시
    // = 0 : 순수 가상 함수, Collider는 직접 만들 수 없고 자식만 만들 수 있음
    virtual bool Raycast(
        const Ray& ray,
        float maxDistance,
        RaycastHit& outHit
    ) const = 0;

    // 월드 좌표 경계 상자
    const AABB& GetBounds() const { return m_Bounds; }

    // ---- Layer ----
    // layer : 0 ~ 31
    void SetLayer(int layer)
    {
        if (layer < 0)  layer = 0;
        if (layer > 31) layer = 31;
        m_Layer = layer;
    }

    int GetLayer() const { return m_Layer; }

    // 이 콜라이더의 레이어가 mask 안에 포함되는지
    // 예 : layer 2 -> 비트 (1 << 2) 가 mask에 켜져 있으면 true
    bool IsInLayerMask(unsigned int layerMask) const
    {
        return (layerMask & (1u << m_Layer)) != 0;
    }

    // ---- Enable ----
    void SetEnabled(bool enabled) { m_Enabled = enabled; }
    bool IsEnabled() const { return m_Enabled; }


    // MeshCollider 등 자식은 이걸 물려받음
    void GetProperties(PropertyList& props) override
    {
        props.Bool("Enabled", &m_Enabled);
        props.Int("Layer", &m_Layer, 0, 31);
    }

protected:
    // 자식 클래스가 자기 모양에 맞게 계산해서 채움
    AABB m_Bounds;

    int  m_Layer = 0;      // 0 = Default
    bool m_Enabled = true;
};