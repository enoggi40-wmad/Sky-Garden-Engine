#pragma once

// =====================================================
// Physics
// 씬 단위 물리 질의 창구
//  - Collider 목록 관리 (Scene::OnComponentAdded에서 자동 등록)
//  - Raycast : 모든 Collider 중 가장 가까운 결과
//  - 전역 중력값 (CharacterController 등이 읽어서 사용)
//  - 나중에 SphereCast, CapsuleCast, Overlap 등을 여기에 추가
//
// Scene *-- Physics      : Scene이 생성/삭제 (포함)
// Physics --> Collider   : 포인터만 보관, 소유 X (연결)
//                          Collider는 GameObject가 소유
// =====================================================

#include <vector>
#include <DirectXMath.h>
#include "CollisionMath.h"

class Collider;

class Physics
{
public:
    void RegisterCollider(Collider* collider);
    void UnregisterCollider(Collider* collider);

    // 모든 Collider에 레이를 쏴서 가장 가까운 결과를 돌려줌
    // layerMask : 검사할 레이어 비트 묶음 (기본 = 전체)
    bool Raycast(
        const Ray& ray,
        float maxDistance,
        RaycastHit& outHit,
        unsigned int layerMask = 0xFFFFFFFFu
    ) const;

    // 전역 중력 (월드 단위 / 초^2)
    void SetGravity(const DirectX::XMFLOAT3& gravity) { m_Gravity = gravity; }
    const DirectX::XMFLOAT3& GetGravity() const { return m_Gravity; }

    int GetColliderCount() const { return (int)m_Colliders.size(); }

private:
    std::vector<Collider*> m_Colliders;

    // 1m = 약 30 월드 단위 기준 : 9.8 x 30 = 약 300
    DirectX::XMFLOAT3 m_Gravity = { 0.0f, -300.0f, 0.0f };
};