#include "SkinnedAnimation.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <atlstr.h>
#include <algorithm>
#include <cstdio>

using namespace DirectX;

// =====================================================
// 보간 함수
// =====================================================

// 위치/스케일 : 선형 보간 (Lerp)
static XMVECTOR SampleVector(const std::vector<VectorKey>& keys, float time, FXMVECTOR defaultValue)
{
    if (keys.empty())
        return defaultValue;

    if (keys.size() == 1 || time <= keys.front().time)
        return XMLoadFloat3(&keys.front().value);

    if (time >= keys.back().time)
        return XMLoadFloat3(&keys.back().value);

    // time보다 큰 첫 번째 키 찾기
    auto next = std::upper_bound(keys.begin(), keys.end(), time,
        [](float t, const VectorKey& k) { return t < k.time; });
    auto prev = next - 1;

    float t = (time - prev->time) / (next->time - prev->time);

    return XMVectorLerp(XMLoadFloat3(&prev->value), XMLoadFloat3(&next->value), t);
}

// 회전 : 구면 선형 보간 (Slerp)
static XMVECTOR SampleQuaternion(const std::vector<QuaternionKey>& keys, float time, FXMVECTOR defaultValue)
{
    if (keys.empty())
        return defaultValue;

    if (keys.size() == 1 || time <= keys.front().time)
        return XMLoadFloat4(&keys.front().value);

    if (time >= keys.back().time)
        return XMLoadFloat4(&keys.back().value);

    auto next = std::upper_bound(keys.begin(), keys.end(), time,
        [](float t, const QuaternionKey& k) { return t < k.time; });
    auto prev = next - 1;

    float t = (time - prev->time) / (next->time - prev->time);

    return XMQuaternionSlerp(XMLoadFloat4(&prev->value), XMLoadFloat4(&next->value), t);
}

XMMATRIX AnimationClip::SampleLocal(
    const AnimationChannel& channel,
    float time,
    const XMFLOAT4X4& bindLocal) const
{
    // 키가 없는 성분은 기본 포즈 값 사용
    XMVECTOR bindScale, bindRotation, bindTranslation;
    XMMatrixDecompose(&bindScale, &bindRotation, &bindTranslation, XMLoadFloat4x4(&bindLocal));

    XMVECTOR scale = SampleVector(channel.scaleKeys, time, bindScale);
    XMVECTOR rotation = SampleQuaternion(channel.rotationKeys, time, bindRotation);
    XMVECTOR translation = SampleVector(channel.positionKeys, time, bindTranslation);

    // 교수님 코드와 같은 XMMatrixAffineTransformation (S * R * T)
    return XMMatrixAffineTransformation(scale, XMVectorZero(), rotation, translation);
}

// =====================================================
// FBX -> AnimationClip
// =====================================================

static int FindNodeByName(const std::vector<SkinnedNode>& nodes, const std::string& name)
{
    for (size_t i = 0; i < nodes.size(); i++)
    {
        if (nodes[i].name == name)
            return (int)i;
    }
    return -1;
}

int LoadAnimationClips(
    const WCHAR* filename,
    const std::vector<SkinnedNode>& nodes,
    std::vector<AnimationClip>& outClips)
{
    Assimp::Importer importer;

    CString filePath = filename;
    std::string strPath = std::string(CT2CA(filePath.GetString()));

    // 모델 로드(SkinnedFbxLoader)와 같은 플래그를 써야 노드 이름이 똑같이 나온다
    const aiScene* scene = importer.ReadFile(
        strPath,
        aiProcess_Triangulate |
        aiProcess_ConvertToLeftHanded |
        aiProcess_JoinIdenticalVertices |
        aiProcess_LimitBoneWeights
    );

    if (!scene || !scene->HasAnimations())
    {
        OutputDebugStringA("[SkinnedAnimation] no animation in file\n");
        return 0;
    }

    int added = 0;

    for (unsigned int a = 0; a < scene->mNumAnimations; a++)
    {
        const aiAnimation* aiAnim = scene->mAnimations[a];

        AnimationClip clip;
        clip.name = aiAnim->mName.C_Str();
        clip.duration = (float)aiAnim->mDuration;
        clip.ticksPerSecond = (aiAnim->mTicksPerSecond > 0.0) ? (float)aiAnim->mTicksPerSecond : 30.0f;

        int matched = 0;

        for (unsigned int c = 0; c < aiAnim->mNumChannels; c++)
        {
            const aiNodeAnim* aiChannel = aiAnim->mChannels[c];

            AnimationChannel channel;
            channel.nodeIndex = FindNodeByName(nodes, aiChannel->mNodeName.C_Str());

            // 모델에 없는 노드의 키는 버린다
            if (channel.nodeIndex < 0)
                continue;

            matched++;

            for (unsigned int k = 0; k < aiChannel->mNumPositionKeys; k++)
            {
                const aiVectorKey& key = aiChannel->mPositionKeys[k];
                channel.positionKeys.push_back({ (float)key.mTime, { key.mValue.x, key.mValue.y, key.mValue.z } });
            }

            for (unsigned int k = 0; k < aiChannel->mNumRotationKeys; k++)
            {
                const aiQuatKey& key = aiChannel->mRotationKeys[k];
                // assimp 쿼터니언은 (w, x, y, z) 순서, DirectX는 (x, y, z, w)
                channel.rotationKeys.push_back({ (float)key.mTime, { key.mValue.x, key.mValue.y, key.mValue.z, key.mValue.w } });
            }

            for (unsigned int k = 0; k < aiChannel->mNumScalingKeys; k++)
            {
                const aiVectorKey& key = aiChannel->mScalingKeys[k];
                channel.scaleKeys.push_back({ (float)key.mTime, { key.mValue.x, key.mValue.y, key.mValue.z } });
            }

            clip.channels.push_back(channel);
        }

        char msg[256];
        sprintf_s(msg, "[SkinnedAnimation] clip '%s' duration=%.1f tps=%.1f channels=%d/%d\n",
            clip.name.c_str(), clip.duration, clip.ticksPerSecond, matched, (int)aiAnim->mNumChannels);
        OutputDebugStringA(msg);

        outClips.push_back(clip);
        added++;
    }

    return added;
}
