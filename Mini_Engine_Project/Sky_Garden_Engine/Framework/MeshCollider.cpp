#include "MeshCollider.h"
#include "GameObject.h"
#include "modelclass.h"

#include <cmath>

using namespace DirectX;

MeshCollider::MeshCollider(
    GameObject* owner,
    ModelClass* model,
    int gridResolution)
    : Collider(owner),
    m_Model(model),
    m_GridResolution(gridResolution < 1 ? 1 : gridResolution)
{
    Rebuild();
}

void MeshCollider::Rebuild()
{
    BuildTriangles();
    BuildGrid();
}

// -------------------------------------------------
// 1. 모델 삼각형을 월드 좌표로 (한 번만) + AABB
// -------------------------------------------------
void MeshCollider::BuildTriangles()
{
    m_Triangles.clear();
    m_Bounds = AABB();   // 빈 상자 (min = +inf, max = -inf)

    if (!m_Model || !m_Model->GetVertices())
        return;

    const ModelVertexData* vertices = m_Model->GetVertices();
    int vertexCount = m_Model->GetVertexCount();

    // 위치 + 회전 + 스케일이 모두 들어간 월드 행렬
    XMMATRIX world = gameObject->transform.GetWorldMatrix();

    auto toWorld = [&world](const ModelVertexData& v)
        {
            XMFLOAT3 result;
            XMStoreFloat3(
                &result,
                XMVector3TransformCoord(XMVectorSet(v.x, v.y, v.z, 1.0f), world)
            );
            return result;
        };

    m_Triangles.reserve(vertexCount / 3);

    // 인덱스 없이 정점 3개 = 삼각형 1개
    for (int i = 0; i + 2 < vertexCount; i += 3)
    {
        Triangle tri;
        tri.v0 = toWorld(vertices[i]);
        tri.v1 = toWorld(vertices[i + 1]);
        tri.v2 = toWorld(vertices[i + 2]);

        m_Triangles.push_back(tri);

        // 꼭짓점마다 상자를 늘림
        m_Bounds.Expand(tri.v0);
        m_Bounds.Expand(tri.v1);
        m_Bounds.Expand(tri.v2);
    }
}

// -------------------------------------------------
// 2. XZ 평면 Grid (내부 최적화)
// -------------------------------------------------
void MeshCollider::BuildGrid()
{
    const int n = m_GridResolution;

    m_Cells.clear();
    m_Cells.resize(n * n);

    if (m_Triangles.empty())
        return;

    float sizeX = m_Bounds.maxPoint.x - m_Bounds.minPoint.x;
    float sizeZ = m_Bounds.maxPoint.z - m_Bounds.minPoint.z;

    // 너비가 0인 경우 (납작한 모델) 0으로 나누지 않게
    m_CellSizeX = fmaxf(sizeX / n, 0.0001f);
    m_CellSizeZ = fmaxf(sizeZ / n, 0.0001f);

    for (int i = 0; i < (int)m_Triangles.size(); i++)
    {
        const Triangle& t = m_Triangles[i];

        // 삼각형을 위에서 본 사각 범위
        float minX = fminf(t.v0.x, fminf(t.v1.x, t.v2.x));
        float maxX = fmaxf(t.v0.x, fmaxf(t.v1.x, t.v2.x));
        float minZ = fminf(t.v0.z, fminf(t.v1.z, t.v2.z));
        float maxZ = fmaxf(t.v0.z, fmaxf(t.v1.z, t.v2.z));

        int x0 = ToCellX(minX), x1 = ToCellX(maxX);
        int z0 = ToCellZ(minZ), z1 = ToCellZ(maxZ);

        // 걸치는 칸 전부에 등록
        for (int z = z0; z <= z1; z++)
            for (int x = x0; x <= x1; x++)
                m_Cells[z * n + x].push_back(i);
    }
}

int MeshCollider::ToCellX(float x) const
{
    int cell = (int)floorf((x - m_Bounds.minPoint.x) / m_CellSizeX);
    if (cell < 0) cell = 0;
    if (cell >= m_GridResolution) cell = m_GridResolution - 1;
    return cell;
}

int MeshCollider::ToCellZ(float z) const
{
    int cell = (int)floorf((z - m_Bounds.minPoint.z) / m_CellSizeZ);
    if (cell < 0) cell = 0;
    if (cell >= m_GridResolution) cell = m_GridResolution - 1;
    return cell;
}

// -------------------------------------------------
// Raycast
// -------------------------------------------------
bool MeshCollider::Raycast(
    const Ray& ray,
    float maxDistance,
    RaycastHit& outHit) const
{
    if (!m_Enabled || m_Triangles.empty())
        return false;

    // 1. AABB : 이 물체 근처가 아니면 바로 끝
    if (!CollisionMath::RayAABB(ray, m_Bounds, maxDistance))
        return false;

    float    closest = maxDistance;
    XMFLOAT3 closestNormal = { 0.0f, 1.0f, 0.0f };
    bool     hit = false;

    // 가장 가까운 삼각형만 남긴다
    auto testTriangle = [&](int index)
        {
            float    distance;
            XMFLOAT3 normal;

            if (CollisionMath::RayTriangle(ray, m_Triangles[index], distance, normal) &&
                distance <= closest)
            {
                closest = distance;
                closestNormal = normal;
                hit = true;
            }
        };

    bool isVertical =
        fabsf(ray.direction.x) < 0.0001f &&
        fabsf(ray.direction.z) < 0.0001f;

    if (isVertical)
    {
        // 2. 수직 레이 : 레이의 x, z가 속한 Grid 칸 하나만 검사
        int cx = ToCellX(ray.origin.x);
        int cz = ToCellZ(ray.origin.z);

        for (int index : m_Cells[cz * m_GridResolution + cx])
            testTriangle(index);
    }
    else
    {
        // 그 외 방향 : 전체 삼각형 검사
        for (int i = 0; i < (int)m_Triangles.size(); i++)
            testTriangle(i);
    }

    if (!hit)
        return false;

    // 3. 결과
    outHit.distance = closest;
    outHit.point = {
        ray.origin.x + ray.direction.x * closest,
        ray.origin.y + ray.direction.y * closest,
        ray.origin.z + ray.direction.z * closest
    };
    outHit.normal = closestNormal;
    outHit.collider = const_cast<MeshCollider*>(this);

    return true;
}