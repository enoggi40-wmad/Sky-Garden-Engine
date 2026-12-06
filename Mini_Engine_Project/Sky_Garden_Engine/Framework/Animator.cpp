#include "Animator.h"
#include "SkinnedModelClass.h"
#include "PropertyList.h"

#include <cmath>

using namespace DirectX;

Animator::Animator(GameObject* ownerObject, SkinnedModelClass* model)
    : Component(ownerObject),
    m_Model(model)
{
}

int Animator::AddClips(const WCHAR* filename)
{
    if (!m_Model)
        return -1;

    int first = (int)m_Clips.size();
    int added = LoadAnimationClips(filename, m_Model->GetNodes(), m_Clips);

    return (added > 0) ? first : -1;
}

void Animator::Play(int clipIndex, bool loop)
{
    if (clipIndex < 0 || clipIndex >= (int)m_Clips.size())
        return;

    // 같은 클립이 재생 중이면 그대로 둔다 (매 프레임 Play를 불러도 안전)
    if (clipIndex == m_CurrentClip && m_IsPlaying)
        return;

    m_CurrentClip = clipIndex;
    m_Time = 0.0f;
    m_Loop = loop;
    m_IsPlaying = true;
}

void Animator::Stop()
{
    m_IsPlaying = false;
}

XMMATRIX Animator::GetWorldTM(int nodeIndex) const
{
    if (nodeIndex < 0 || nodeIndex >= (int)m_WorldTMs.size())
        return XMMatrixIdentity();

    return XMLoadFloat4x4(&m_WorldTMs[nodeIndex]);
}

void Animator::Update(float deltaTime)
{
    if (!m_Model)
        return;

    std::vector<SkinnedNode>& nodes = m_Model->GetNodes();
    size_t nodeCount = nodes.size();

    m_LocalTMs.resize(nodeCount);
    m_WorldTMs.resize(nodeCount);

    const AnimationClip* clip = nullptr;

    if (m_CurrentClip >= 0 && m_CurrentClip < (int)m_Clips.size())
        clip = &m_Clips[m_CurrentClip];

    // -------------------------------------------------
    // 1. 시간 진행 (초 -> tick)
    // -------------------------------------------------
    if (clip && m_IsPlaying)
    {
        m_Time += deltaTime * clip->ticksPerSecond * m_Speed;

        if (m_Time >= clip->duration)
        {
            if (m_Loop && clip->duration > 0.0f)
            {
                m_Time = fmodf(m_Time, clip->duration);
            }
            else
            {
                m_Time = clip->duration;   // 마지막 포즈에서 멈춤
                m_IsPlaying = false;
            }
        }
    }

    // -------------------------------------------------
    // 2. 로컬 행렬 : 기본 포즈 -> 키프레임이 있는 노드만 덮어쓰기
    // -------------------------------------------------
    for (size_t i = 0; i < nodeCount; i++)
    {
        m_LocalTMs[i] = nodes[i].localTM;
    }

    if (clip)
    {
        for (const AnimationChannel& channel : clip->channels)
        {
            XMMATRIX local = clip->SampleLocal(channel, m_Time, nodes[channel.nodeIndex].localTM);
            XMStoreFloat4x4(&m_LocalTMs[channel.nodeIndex], local);
        }
    }

    // -------------------------------------------------
    // 3. 월드 행렬 : worldTM = localTM * parent.worldTM
    //    (노드 목록은 부모가 항상 자식보다 앞에 있음)
    // -------------------------------------------------
    for (size_t i = 0; i < nodeCount; i++)
    {
        XMMATRIX local = XMLoadFloat4x4(&m_LocalTMs[i]);
        int parent = nodes[i].parentIndex;

        XMMATRIX world = (parent < 0)
            ? local
            : local * XMLoadFloat4x4(&m_WorldTMs[parent]);

        XMStoreFloat4x4(&m_WorldTMs[i], world);
    }

    m_HasPose = true;
}


void Animator::GetProperties(PropertyList& props)
{
    props.Float("Speed", &m_Speed, 0.01f, 0.0f, 10.0f);
}
