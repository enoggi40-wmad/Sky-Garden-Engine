#pragma once

// =====================================================
// Animator
// 애니메이션 클립을 재생하고 매 프레임 노드 worldTM을 계산하는 컴포넌트
// (교수님 SkinModel::UpdateNodeTM + PlayAni 부분)
//
// SkinnedModelRenderer가 GetWorldTM()을 읽어서 뼈 행렬을 만든다
// =====================================================

#include "Component.h"
#include "SkinnedAnimation.h"

#include <Windows.h>
#include <DirectXMath.h>
#include <vector>

class SkinnedModelClass;

class Animator : public Component
{
public:
    Animator(GameObject* ownerObject, SkinnedModelClass* model);
    virtual ~Animator() = default;

    void Update(float deltaTime) override;

    // FBX에 들어 있는 클립을 추가. 반환값 = 첫 클립 번호 (실패 시 -1)
    int AddClips(const WCHAR* filename);

    // 클립 재생 (같은 클립이 이미 재생 중이면 처음부터 다시 하지 않음)
    void Play(int clipIndex, bool loop = true);
    void Stop();

    int  GetCurrentClip() const { return m_CurrentClip; }
    bool IsPlaying() const { return m_IsPlaying; }
    int  GetClipCount() const { return (int)m_Clips.size(); }

    void SetSpeed(float speed) { m_Speed = speed; }
    float GetSpeed() const { return m_Speed; }

    // 렌더러에서 사용
    bool HasPose() const { return m_HasPose; }
    DirectX::XMMATRIX GetWorldTM(int nodeIndex) const;

	void GetProperties(PropertyList& props) override;

private:
    SkinnedModelClass* m_Model;

    std::vector<AnimationClip> m_Clips;

    int   m_CurrentClip = -1;
    float m_Time = 0.0f;           // tick 단위 현재 시간
    float m_Speed = 1.0f;
    bool  m_Loop = true;
    bool  m_IsPlaying = false;

    // 노드별 행렬 (힙 정렬 문제 때문에 XMFLOAT4X4로 저장)
    std::vector<DirectX::XMFLOAT4X4> m_LocalTMs;
    std::vector<DirectX::XMFLOAT4X4> m_WorldTMs;
    bool m_HasPose = false;
};
