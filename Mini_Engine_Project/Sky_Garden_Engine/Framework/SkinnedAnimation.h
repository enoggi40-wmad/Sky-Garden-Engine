#pragma once

// =====================================================
// SkinnedAnimation
// 애니메이션 클립(키프레임) 데이터 + 보간 + FBX에서 클립 읽기
// (교수님 Animation.h/.cpp + ModelLoader::ProcessAnimation 부분)
// =====================================================

#include <Windows.h>
#include <DirectXMath.h>
#include <string>
#include <vector>

#include "SkinnedMeshData.h"

// 위치/스케일 키
struct VectorKey
{
    float time;                    // tick 단위
    DirectX::XMFLOAT3 value;
};

// 회전 키 (쿼터니언)
struct QuaternionKey
{
    float time;
    DirectX::XMFLOAT4 value;       // x, y, z, w
};

// 노드 하나의 키프레임 (assimp aiNodeAnim)
struct AnimationChannel
{
    int nodeIndex = -1;            // 모델 노드 번호 (이름으로 연결)
    std::vector<VectorKey>     positionKeys;
    std::vector<QuaternionKey> rotationKeys;
    std::vector<VectorKey>     scaleKeys;
};

// 클립 하나 (Idle, Walking ...)
struct AnimationClip
{
    std::string name;
    float duration = 0.0f;         // tick 단위 길이
    float ticksPerSecond = 30.0f;
    std::vector<AnimationChannel> channels;

    // time(tick)에서의 채널 로컬 행렬 (S * R * T)
    // 키가 없는 성분은 bindLocal(기본 포즈)에서 가져온다
    DirectX::XMMATRIX SampleLocal(
        const AnimationChannel& channel,
        float time,
        const DirectX::XMFLOAT4X4& bindLocal) const;
};

// FBX 파일 안의 애니메이션을 전부 읽어서 outClips 뒤에 추가
// nodes : 모델의 노드 목록 (채널 이름 -> 노드 번호 연결용)
// 반환값 : 추가된 클립 수 (실패 시 0)
int LoadAnimationClips(
    const WCHAR* filename,
    const std::vector<SkinnedNode>& nodes,
    std::vector<AnimationClip>& outClips);
