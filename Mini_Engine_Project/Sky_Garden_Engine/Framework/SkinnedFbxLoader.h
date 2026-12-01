#pragma once

// =====================================================
// SkinnedFbxLoader
// assimp로 캐릭터 FBX의 메쉬 / 노드 계층 / 뼈 / 가중치를 읽는다.
// (교수님 ModelLoader의 ProcessNode / ProcessMesh / ProcessSkin 부분)
// 애니메이션 클립(LoadAnimation)은 다음 단계에서 추가
// =====================================================

#include <Windows.h>
#include "SkinnedMeshData.h"

struct aiNode;
struct aiMesh;
struct aiScene;

class SkinnedFbxLoader
{
public:
    bool Load(const WCHAR* filename, SkinnedModelData& outData);

private:
    void ProcessNode(const aiNode* node, int parentIndex, SkinnedModelData& data);
    void ProcessMesh(const aiMesh* mesh, int nodeIndex, SkinnedModelData& data);
    void ProcessSkin(const aiMesh* mesh, SkinnedSubMesh& subMesh, unsigned int baseVertex, SkinnedModelData& data);

    int FindNode(const std::string& name, const SkinnedModelData& data) const;

    const aiScene* m_Scene = nullptr;
};
