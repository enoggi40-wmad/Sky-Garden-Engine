#include "Physics.h"
#include "Collider.h"

#include <algorithm>

void Physics::RegisterCollider(Collider* collider)
{
    if (!collider)
        return;

    // 중복 등록 방지
    if (std::find(m_Colliders.begin(), m_Colliders.end(), collider) != m_Colliders.end())
        return;

    m_Colliders.push_back(collider);
}

void Physics::UnregisterCollider(Collider* collider)
{
    m_Colliders.erase(
        std::remove(m_Colliders.begin(), m_Colliders.end(), collider),
        m_Colliders.end()
    );
}

bool Physics::Raycast(
    const Ray& ray,
    float maxDistance,
    RaycastHit& outHit,
    unsigned int layerMask) const
{
    bool  hitAny = false;
    float closest = maxDistance;

    for (Collider* collider : m_Colliders)
    {
        // 꺼진 콜라이더, 마스크에 없는 레이어는 건너뜀
        if (!collider->IsEnabled() || !collider->IsInLayerMask(layerMask))
            continue;

        RaycastHit hit;

        // 가상 함수 : 실제로는 MeshCollider::Raycast 등이 실행됨 (다형성)
        // closest를 넘겨서, 이미 찾은 것보다 먼 곳은 검사하지 않음
        if (collider->Raycast(ray, closest, hit))
        {
            closest = hit.distance;
            outHit = hit;
            hitAny = true;
        }
    }

    return hitAny;
}