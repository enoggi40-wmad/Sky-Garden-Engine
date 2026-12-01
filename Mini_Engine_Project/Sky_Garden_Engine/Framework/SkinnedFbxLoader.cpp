#include "SkinnedFbxLoader.h"

// 엔진에 이미 있는 x86 assimp lib (FbxLoader.cpp와 같은 lib)
#pragma comment(lib, "lib/assimp-vc142-mtd.lib")

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <atlstr.h>
#include <float.h>
#include <algorithm>
#include <cstdio>

using namespace DirectX;

// assimp 행렬(열벡터 기준) -> DirectX 행렬(행벡터 기준)
// 교수님 코드의 XMMatrixTranspose(XMMATRIX(m[0]))와 같은 처리
static XMFLOAT4X4 ToXMFloat4x4(const aiMatrix4x4& m)
{
    XMMATRIX mat = XMMatrixTranspose(XMMATRIX(&m.a1));

    XMFLOAT4X4 result;
    XMStoreFloat4x4(&result, mat);
    return result;
}

bool SkinnedFbxLoader::Load(const WCHAR* filename, SkinnedModelData& outData)
{
    Assimp::Importer importer;

    CString filePath = filename;
    std::string strPath = std::string(CT2CA(filePath.GetString()));

    m_Scene = importer.ReadFile(
        strPath,
        aiProcess_Triangulate |
        aiProcess_ConvertToLeftHanded |
        aiProcess_JoinIdenticalVertices |
        aiProcess_LimitBoneWeights          // 정점당 뼈 최대 4개로 정리
    );

    if (!m_Scene || !m_Scene->mRootNode)
    {
        OutputDebugStringA("[SkinnedFbxLoader] ReadFile failed\n");
        return false;
    }

    outData = SkinnedModelData();

    outData.boundsMin = { FLT_MAX,  FLT_MAX,  FLT_MAX };
    outData.boundsMax = { -FLT_MAX, -FLT_MAX, -FLT_MAX };

    // 1) 노드 계층을 먼저 전부 만든다 (뼈가 노드 이름으로 연결되기 때문)
    ProcessNode(m_Scene->mRootNode, -1, outData);

    // 2) 노드를 다시 돌면서 메쉬 + 스킨 정보를 만든다
    std::vector<const aiNode*> stack = { m_Scene->mRootNode };

    while (!stack.empty())
    {
        const aiNode* node = stack.back();
        stack.pop_back();

        int nodeIndex = FindNode(node->mName.C_Str(), outData);

        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            ProcessMesh(m_Scene->mMeshes[node->mMeshes[i]], nodeIndex, outData);
        }

        for (unsigned int i = 0; i < node->mNumChildren; i++)
        {
            stack.push_back(node->mChildren[i]);
        }
    }

    // 3) 디버그 출력 (VS 출력 창에서 확인)
    char msg[256];
    sprintf_s(msg,
        "[SkinnedFbxLoader] nodes=%d meshes=%d vertices=%d indices=%d\n",
        (int)outData.nodes.size(), (int)outData.meshes.size(),
        (int)outData.vertices.size(), (int)outData.indices.size());
    OutputDebugStringA(msg);

    for (size_t i = 0; i < outData.meshes.size(); i++)
    {
        sprintf_s(msg, "[SkinnedFbxLoader]   mesh %d : bones=%d\n",
            (int)i, (int)outData.meshes[i].bones.size());
        OutputDebugStringA(msg);
    }

    sprintf_s(msg, "[SkinnedFbxLoader] bounds min(%.1f %.1f %.1f) max(%.1f %.1f %.1f)\n",
        outData.boundsMin.x, outData.boundsMin.y, outData.boundsMin.z,
        outData.boundsMax.x, outData.boundsMax.y, outData.boundsMax.z);
    OutputDebugStringA(msg);

    m_Scene = nullptr;   // importer가 사라지면 scene도 해제됨

    return !outData.vertices.empty();
}

void SkinnedFbxLoader::ProcessNode(const aiNode* node, int parentIndex, SkinnedModelData& data)
{
    SkinnedNode info;
    info.name = node->mName.C_Str();
    info.parentIndex = parentIndex;
    info.localTM = ToXMFloat4x4(node->mTransformation);
    XMStoreFloat4x4(&info.worldTM, XMMatrixIdentity());

    data.nodes.push_back(info);
    int myIndex = (int)data.nodes.size() - 1;

    for (unsigned int i = 0; i < node->mNumChildren; i++)
    {
        ProcessNode(node->mChildren[i], myIndex, data);
    }
}

void SkinnedFbxLoader::ProcessMesh(const aiMesh* mesh, int nodeIndex, SkinnedModelData& data)
{
    SkinnedSubMesh subMesh;
    subMesh.startIndex = (unsigned int)data.indices.size();
    subMesh.baseVertex = (int)data.vertices.size();
    subMesh.nodeIndex = nodeIndex;

    unsigned int baseVertex = (unsigned int)data.vertices.size();

    // 정점
    for (unsigned int i = 0; i < mesh->mNumVertices; i++)
    {
        SkinnedVertex v = {};

        v.position = { mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z };

        if (mesh->HasTextureCoords(0))
            v.texture = { mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y };

        if (mesh->HasNormals())
            v.normal = { mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z };

        v.boneIndex = { 0, 0, 0, 0 };
        v.boneWeight = { 0.0f, 0.0f, 0.0f, 0.0f };

        data.vertices.push_back(v);

        // 크기 확인용 바운딩 박스
        data.boundsMin.x = (std::min)(data.boundsMin.x, v.position.x);
        data.boundsMin.y = (std::min)(data.boundsMin.y, v.position.y);
        data.boundsMin.z = (std::min)(data.boundsMin.z, v.position.z);
        data.boundsMax.x = (std::max)(data.boundsMax.x, v.position.x);
        data.boundsMax.y = (std::max)(data.boundsMax.y, v.position.y);
        data.boundsMax.z = (std::max)(data.boundsMax.z, v.position.z);
    }

    // 인덱스 (메쉬 기준 번호 그대로, DrawIndexed의 baseVertex로 보정)
    for (unsigned int i = 0; i < mesh->mNumFaces; i++)
    {
        const aiFace& face = mesh->mFaces[i];

        if (face.mNumIndices != 3)
            continue;

        data.indices.push_back(face.mIndices[0]);
        data.indices.push_back(face.mIndices[1]);
        data.indices.push_back(face.mIndices[2]);
    }

    subMesh.indexCount = (unsigned int)data.indices.size() - subMesh.startIndex;

    // 뼈 / 가중치
    ProcessSkin(mesh, subMesh, baseVertex, data);

    data.meshes.push_back(subMesh);
}

void SkinnedFbxLoader::ProcessSkin(const aiMesh* mesh, SkinnedSubMesh& subMesh,
    unsigned int baseVertex, SkinnedModelData& data)
{
    if (mesh->mNumBones > MAX_SKIN_BONES)
    {
        OutputDebugStringA("[SkinnedFbxLoader] WARNING: bones > MAX_SKIN_BONES\n");
    }

    for (unsigned int b = 0; b < mesh->mNumBones; b++)
    {
        const aiBone* aiBoneInfo = mesh->mBones[b];

        SkinnedBone bone;
        bone.offsetTM = ToXMFloat4x4(aiBoneInfo->mOffsetMatrix);
        bone.nodeIndex = FindNode(aiBoneInfo->mName.C_Str(), data);
        subMesh.bones.push_back(bone);

        // 이 뼈가 영향을 주는 정점들에 (뼈 번호, 가중치)를 빈 칸에 채운다
        for (unsigned int w = 0; w < aiBoneInfo->mNumWeights; w++)
        {
            unsigned int vertexId = baseVertex + aiBoneInfo->mWeights[w].mVertexId;
            float weight = aiBoneInfo->mWeights[w].mWeight;

            SkinnedVertex& v = data.vertices[vertexId];

            if (v.boneWeight.x == 0.0f) { v.boneIndex.x = b; v.boneWeight.x = weight; }
            else if (v.boneWeight.y == 0.0f) { v.boneIndex.y = b; v.boneWeight.y = weight; }
            else if (v.boneWeight.z == 0.0f) { v.boneIndex.z = b; v.boneWeight.z = weight; }
            else if (v.boneWeight.w == 0.0f) { v.boneIndex.w = b; v.boneWeight.w = weight; }
        }
    }
}

int SkinnedFbxLoader::FindNode(const std::string& name, const SkinnedModelData& data) const
{
    for (size_t i = 0; i < data.nodes.size(); i++)
    {
        if (data.nodes[i].name == name)
            return (int)i;
    }

    return -1;
}
