#pragma once

// =====================================================
// CollisionMath
// 충돌 계산에 쓰는 기본 도형과 판정 함수 (상태 없음)
//
// Ray        : 시작점 + 방향 (방향은 정규화)
// AABB       : 축 정렬 경계 상자 (빠른 1차 검사용)
// Triangle   : 월드 좌표 삼각형 (정확한 2차 검사용)
// RaycastHit : Raycast 결과
// =====================================================

#include <DirectXMath.h>
#include <cfloat>
#include <cmath>

class Collider;

struct Ray
{
    DirectX::XMFLOAT3 origin;
    DirectX::XMFLOAT3 direction;   // 반드시 정규화된 방향
};

struct AABB
{
    // Windows.h의 min/max 매크로와 겹치지 않게 이름을 minPoint/maxPoint로
    DirectX::XMFLOAT3 minPoint = { FLT_MAX,  FLT_MAX,  FLT_MAX };
    DirectX::XMFLOAT3 maxPoint = { -FLT_MAX, -FLT_MAX, -FLT_MAX };

    // 점 하나를 포함하도록 상자를 늘림
    void Expand(const DirectX::XMFLOAT3& p)
    {
        minPoint.x = fminf(minPoint.x, p.x);
        minPoint.y = fminf(minPoint.y, p.y);
        minPoint.z = fminf(minPoint.z, p.z);

        maxPoint.x = fmaxf(maxPoint.x, p.x);
        maxPoint.y = fmaxf(maxPoint.y, p.y);
        maxPoint.z = fmaxf(maxPoint.z, p.z);
    }
};

struct Triangle
{
    DirectX::XMFLOAT3 v0;
    DirectX::XMFLOAT3 v1;
    DirectX::XMFLOAT3 v2;
};

// Raycast 결과
struct RaycastHit
{
    float distance = FLT_MAX;                    // 레이 시작점에서 맞은 곳까지 거리
    DirectX::XMFLOAT3 point = { 0, 0, 0 };      // 맞은 위치 (월드)
    DirectX::XMFLOAT3 normal = { 0, 1, 0 };      // 맞은 면의 방향 (레이 쪽을 향함)
    Collider* collider = nullptr;                // 맞은 콜라이더 (소유 X)
};

namespace CollisionMath
{
    // -------------------------------------------------
    // Ray vs AABB (Slab 방식)
    // 축마다 레이가 상자의 두 면 사이에 있는 구간 [t1, t2]를 구하고
    // 세 축 구간이 모두 겹치면 상자를 통과한다
    // -------------------------------------------------
    inline bool RayAABB(const Ray& ray, const AABB& box, float maxDistance)
    {
        const float origin[3] = { ray.origin.x,    ray.origin.y,    ray.origin.z };
        const float dir[3] = { ray.direction.x, ray.direction.y, ray.direction.z };
        const float bmin[3] = { box.minPoint.x,  box.minPoint.y,  box.minPoint.z };
        const float bmax[3] = { box.maxPoint.x,  box.maxPoint.y,  box.maxPoint.z };

        float tNear = 0.0f;          // 레이 뒤쪽은 무시
        float tFar = maxDistance;   // 너무 먼 곳은 무시

        for (int i = 0; i < 3; i++)
        {
            // 이 축과 평행한 레이 : 이 축 방향으로는 안 움직이므로
            // 시작점이 두 면 사이에 없으면 절대 상자에 못 들어감
            if (fabsf(dir[i]) < 1e-8f)
            {
                if (origin[i] < bmin[i] || origin[i] > bmax[i])
                    return false;

                continue;
            }

            // P(t) = origin + dir * t 가 두 면에 닿는 t
            float inv = 1.0f / dir[i];
            float t1 = (bmin[i] - origin[i]) * inv;
            float t2 = (bmax[i] - origin[i]) * inv;

            // t1 = 들어가는 시점, t2 = 나가는 시점이 되도록 정렬
            if (t1 > t2) { float temp = t1; t1 = t2; t2 = temp; }

            // 겹치는 구간만 남김 : 가장 늦게 들어온 시점 ~ 가장 빨리 나간 시점
            tNear = fmaxf(tNear, t1);
            tFar = fminf(tFar, t2);

            // 들어오기 전에 이미 나갔음 : 빗나감
            if (tNear > tFar)
                return false;
        }

        return true;
    }

    // -------------------------------------------------
    // Ray vs Triangle (Moller-Trumbore)
    // 레이 위의 점 = 삼각형 위의 점 (무게중심 좌표 u, v) 을 한 번에 풀어서
    // 0 <= u, 0 <= v, u + v <= 1 이고 t > 0 이면 맞음
    // 모델의 앞뒷면 방향을 모르므로 양면 모두 판정
    // outNormal : 면의 노멀, 항상 레이가 온 쪽을 향하도록 뒤집음
    // -------------------------------------------------
    inline bool RayTriangle(
        const Ray& ray,
        const Triangle& tri,
        float& outDistance,
        DirectX::XMFLOAT3& outNormal)
    {
        using namespace DirectX;

        const float EPSILON = 1e-7f;

        XMVECTOR origin = XMLoadFloat3(&ray.origin);
        XMVECTOR dir = XMLoadFloat3(&ray.direction);

        XMVECTOR v0 = XMLoadFloat3(&tri.v0);
        XMVECTOR v1 = XMLoadFloat3(&tri.v1);
        XMVECTOR v2 = XMLoadFloat3(&tri.v2);

        XMVECTOR edge1 = v1 - v0;
        XMVECTOR edge2 = v2 - v0;

        XMVECTOR p = XMVector3Cross(dir, edge2);
        float det = XMVectorGetX(XMVector3Dot(edge1, p));

        // det가 0에 가까우면 레이가 삼각형과 평행
        if (fabsf(det) < EPSILON)
            return false;

        float invDet = 1.0f / det;

        XMVECTOR s = origin - v0;
        float u = XMVectorGetX(XMVector3Dot(s, p)) * invDet;
        if (u < 0.0f || u > 1.0f)
            return false;

        XMVECTOR q = XMVector3Cross(s, edge1);
        float v = XMVectorGetX(XMVector3Dot(dir, q)) * invDet;
        if (v < 0.0f || u + v > 1.0f)
            return false;

        float t = XMVectorGetX(XMVector3Dot(edge2, q)) * invDet;
        if (t <= EPSILON)
            return false;   // 레이 뒤쪽

        // 면 노멀 = 두 변의 외적
        XMVECTOR normal = XMVector3Normalize(XMVector3Cross(edge1, edge2));

        // 레이와 같은 방향을 보고 있으면 뒤집어서 레이 쪽을 향하게
        if (XMVectorGetX(XMVector3Dot(normal, dir)) > 0.0f)
            normal = XMVectorNegate(normal);

        outDistance = t;
        XMStoreFloat3(&outNormal, normal);
        return true;
    }
}