#pragma once

#include <DirectXMath.h>
#include <string>
#include <vector>

// 정점: Position / UV / Normal + 뼈 인덱스 4개 + 가중치 4개
struct SkinnedVertex
{
	DirectX::XMFLOAT3 position;
	DirectX::XMFLOAT2 texture;
	DirectX::XMFLOAT3 normal;
	DirectX::XMUINT4  boneIndex;
	DirectX::XMFLOAT4 boneWeight;
};

// 노드(뼈대 계층) 하나
struct SkinnedNode
{
	std::string name;
	int parentIndex = -1;              // 부모 노드 번호 (-1 = 루트)
	DirectX::XMFLOAT4X4 localTM;       // FBX에 저장된 기본 로컬 변환
	DirectX::XMFLOAT4X4 worldTM;       // 매 프레임 계산되는 월드 변환
};

// 메쉬에 연결된 뼈 하나
struct SkinnedBone
{
	int nodeIndex = -1;                // 연결된 노드 번호
	DirectX::XMFLOAT4X4 offsetTM;      // 바인드 포즈 -> 뼈 공간 (assimp mOffsetMatrix)
};

// 메쉬 하나 (인덱스 버퍼 안의 구간 + 자기 뼈 목록)
struct SkinnedSubMesh
{
	unsigned int startIndex = 0;
	unsigned int indexCount = 0;
	int baseVertex = 0;
	int nodeIndex = -1;                // 이 메쉬가 붙어 있는 노드 (뼈가 없는 메쉬용)
	std::vector<SkinnedBone> bones;    // 정점의 boneIndex는 이 배열의 번호
};

// 로더가 채워서 SkinnedModelClass에 넘기는 전체 데이터
struct SkinnedModelData
{
	std::vector<SkinnedVertex>  vertices;
	std::vector<unsigned long>  indices;
	std::vector<SkinnedSubMesh> meshes;
	std::vector<SkinnedNode>    nodes;  // 부모가 항상 자식보다 앞에 있음

	DirectX::XMFLOAT3 boundsMin = { 0, 0, 0 };
	DirectX::XMFLOAT3 boundsMax = { 0, 0, 0 };
};

// 셰이더 상수 버퍼 크기와 맞춰야 함 (skinnedShader.hlsl)
constexpr int MAX_SKIN_BONES = 128;