#pragma once

// =====================================================
// PlayerController
// WASD 이동 + Shift 달리기 + Space 점프
// 이동 방향으로 캐릭터가 몸을 돌리고, 상태에 맞는 클립을 Animator에 재생시킨다
// (교수님 TestScene::Render 안 조작 코드를 컴포넌트로 분리)
// =====================================================

#include "Component.h"
#include <DirectXMath.h>

class Transform;
class Animator;

class PlayerController : public Component
{
public:
    // cameraTransform : 이동 기준 카메라 (W = 카메라가 보는 방향)
    //                   nullptr이면 월드 기준 (W = +Z)
    PlayerController(
        GameObject* ownerObject,
        const Transform* cameraTransform = nullptr
    );

    void Update(float deltaTime) override;

    // 클립 번호 (Animator::AddClips 순서)
    void SetClips(int idle, int walk, int run, int jump);

    // 이동 속도 (월드 단위 / 초), 회전 속도 (도 / 초)
    void SetSpeeds(float walkSpeed, float runSpeed, float turnSpeed);

    void SetCamera(const Transform* cameraTransform) { m_Camera = cameraTransform; }

	void GetProperties(PropertyList& props) override;

private:
    const Transform* m_Camera;

    int m_IdleClip = 0;
    int m_WalkClip = 1;
    int m_RunClip = 2;
    int m_JumpClip = 3;

    float m_WalkSpeed = 40.0f;
    float m_RunSpeed = 110.0f;
    float m_TurnSpeed = 720.0f;

    float m_Yaw = 0.0f;            // 현재 바라보는 방향 (도)
    bool  m_YawInitialized = false;
    bool  m_PrevJumpKey = false;   // Space 눌림 순간 감지용
};
