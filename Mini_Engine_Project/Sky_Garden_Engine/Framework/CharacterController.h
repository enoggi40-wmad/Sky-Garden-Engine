#pragma once

// =====================================================
// CharacterController
// 캐릭터 이동 규칙 : 중력, 바닥 붙이기, 계단 오르기
// 충돌 판정은 직접 하지 않고 Physics에 질의한다
//
// ApplyGravity : y 속도만 누적 (위치는 안 바꿈), 중력값은 Physics에서 읽음
// Move         : x, z 이동 + y 속도만큼 낙하 + ProbeGround로 바닥 처리
//                위치는 여기서만 바뀜
// ProbeGround  : 발밑 바닥 찾기 (지금은 수직 레이, 나중에 CapsuleCast로 교체)
//
// CharacterController --> Physics : 연결 (Scene이 소유)
// Collider가 아님 : 질의를 "하는" 쪽이라 Physics에 등록하지 않음
// 단위는 월드 단위
// =====================================================

#include "Component.h"
#include "CollisionMath.h"
#include <DirectXMath.h>

class Physics;

class CharacterController : public Component
{
public:
    // physics를 안 주면 붙어 있는 Scene의 Physics를 씀 (Add Component용)
    CharacterController(GameObject* owner, Physics* physics = nullptr);

    // 1. 중력 : 떨어지는 속도만 누적 (바닥에 있으면 안 쌓음)
    void ApplyGravity(float deltaTime);

    // 2. 이동 : motion = 이번 프레임 수평 이동량 (x, z), y는 무시
    void Move(const DirectX::XMFLOAT3& motion, float deltaTime);

    bool  IsGrounded() const { return m_IsGrounded; }
    float GetVelocityY() const { return m_VelocityY; }

    // 마지막으로 밟은 바닥 정보 (IsGrounded일 때만 의미 있음)
    const RaycastHit& GetGroundHit() const { return m_GroundHit; }

    // 계단 한 칸 최대 높이 : 이보다 낮은 턱은 올라감
    void SetStepOffset(float value) { m_StepOffset = value; }

    // 땅 위에 있을 때 아래로 붙는 거리 : 계단 내려갈 때 붕 뜨지 않게
    void SetSnapDistance(float value) { m_SnapDistance = value; }

    // transform 위치 기준 발바닥 위치 (원점이 발이면 0, 몸 중앙이면 음수)
    void SetFootOffset(float value) { m_FootOffset = value; }

    void SetMaxFallSpeed(float value) { m_MaxFallSpeed = value; }

    // 바닥으로 인정할 레이어 (기본 = 전체)
    void SetGroundLayerMask(unsigned int mask) { m_GroundMask = mask; }

    // 장애물 검사 높이 (보통 캐릭터 키)
    // 발 + stepOffset ~ 발 + 이 높이 사이에 무언가 있으면 막힘
    void SetObstacleCheckHeight(float value) { m_ObstacleCheckHeight = value; }

	void GetProperties(PropertyList& props) override;

private:
    // 직접 받은 Physics가 있으면 그것, 없으면 Scene의 것
    Physics* FindPhysics() const;


    // 발밑 바닥 찾기
    // footPosition : 발바닥 월드 위치, downReach : 발 아래로 찾을 거리
    bool ProbeGround(
        const DirectX::XMFLOAT3& footPosition,
        float downReach,
        RaycastHit& outHit
    ) const;

    // 이동하려는 위치에 너무 높은 장애물이 있는지 검사 (있으면 true)
    bool IsBlocked(const DirectX::XMFLOAT3& footPosition) const;

private:
    Physics* m_Physics = nullptr;

    float m_VelocityY = 0.0f;
    bool  m_IsGrounded = false;
    RaycastHit m_GroundHit;

    float m_MaxFallSpeed = 1000.0f;   // 월드 단위 / 초
    float m_StepOffset = 15.0f;
    float m_SnapDistance = 15.0f;
    float m_FootOffset = 0.0f;
    float m_ObstacleCheckHeight = 50.0f;   // 캐릭터 키 정도

    unsigned int m_GroundMask = 0xFFFFFFFFu;
};