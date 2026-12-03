#pragma once

// =====================================================
// MeshCollider
// 모델의 실제 삼각형으로 충돌을 처리하는 Collider
//
// 1. 생성할 때 모델 삼각형을 월드 좌표로 한 번만 변환해서 저장
// 2. 전체를 감싸는 AABB 계산 (m_Bounds)
// 3. 내부 최적화 : XZ 평면 N x N Grid
//    삼각형마다 자기가 걸치는 칸에 등록
//
// Raycast
//   AABB 검사 -> 수직 레이 : Grid 칸 하나의 삼각형만 검사 (빠름)
//             -> 그 외    : 전체 삼각형 검사 (정확, 느림)
//   나중에 Grid 대신 BVH 등으로 바꿔도 밖의 코드는 그대로
//
// 주의 : 움직이지 않는 물체용. Transform을 다 설정한 뒤에 AddComponent 할 것
//        (Transform을 바꿨다면 Rebuild() 호출)
//
// MeshCollider --> ModelClass : 연결 (읽기만, 소유는 ResourceManager)
// =====================================================

#include "Collider.h"
#include <vector>

class ModelClass;

class MeshCollider : public Collider
{
public:
    // gridResolution : 한 변의 칸 수 (32 -> 32 x 32 = 1024칸)
    MeshCollider(
        GameObject* owner,
        ModelClass* model,
        int gridResolution = 32
    );

    bool Raycast(
        const Ray& ray,
        float maxDistance,
        RaycastHit& outHit
    ) const override;

    // Transform이 바뀌었을 때 삼각형, AABB, Grid를 다시 만든다
    void Rebuild();

    int GetTriangleCount() const { return (int)m_Triangles.size(); }

private:
    void BuildTriangles();
    void BuildGrid();

    // 월드 좌표 -> 칸 번호 (범위 밖이면 가장자리 칸)
    int ToCellX(float x) const;
    int ToCellZ(float z) const;

private:
    ModelClass* m_Model = nullptr;

    int m_GridResolution = 32;

    // 월드 좌표 삼각형 목록
    std::vector<Triangle> m_Triangles;

    // m_Cells[z * N + x] = 그 칸에 걸친 삼각형 번호 목록
    std::vector<std::vector<int>> m_Cells;

    float m_CellSizeX = 1.0f;
    float m_CellSizeZ = 1.0f;
};