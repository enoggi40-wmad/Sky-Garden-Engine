#include "CharacterController.h"
#include "GameObject.h"
#include "Transform.h"
#include "Physics.h"
#include "PropertyList.h"
#include "ComponentFactory.h"
#include "Scene.h"

#include <cmath>

using namespace DirectX;

CharacterController::CharacterController(GameObject* owner, Physics* physics)
    : Component(owner),
    m_Physics(physics)
{
}

// -------------------------------------------------
// 중력 : 가속도(Physics 전역 중력)를 속도(m_VelocityY)에 적용
// 위치는 건드리지 않음 (위치 + 바닥 검사는 Move에서 한 번에)
// -------------------------------------------------
void CharacterController::ApplyGravity(float deltaTime)
{
    Physics* physics = FindPhysics();
    if (!physics)
        return;

    // 바닥에 서 있으면 속도를 쌓지 않음
    if (m_IsGrounded && m_VelocityY <= 0.0f)
        return;

    m_VelocityY += physics->GetGravity().y * deltaTime;   // gravity.y 는 음수

    // 최대 낙하 속도 제한
    if (m_VelocityY < -m_MaxFallSpeed)
        m_VelocityY = -m_MaxFallSpeed;
}

// -------------------------------------------------
// 발밑 바닥 찾기 (지금은 수직 레이 1개)
// 레이 : 발 위 stepOffset 에서 아래로, 길이 = stepOffset + downReach
//   -> 발보다 stepOffset 이내로 높은 턱 (계단 윗칸) 도 찾음
//   -> 발 아래 downReach 이내의 바닥도 찾음
// -------------------------------------------------
bool CharacterController::ProbeGround(
    const XMFLOAT3& footPosition,
    float downReach,
    RaycastHit& outHit) const
{
    Physics* physics = FindPhysics();
    if (!physics)
        return false;

    Ray ray;
    ray.origin = { footPosition.x, footPosition.y + m_StepOffset, footPosition.z };
    ray.direction = { 0.0f, -1.0f, 0.0f };

    float rayLength = m_StepOffset + downReach;

    return physics->Raycast(ray, rayLength, outHit, m_GroundMask);
}

// -------------------------------------------------
// 장애물 검사
// 이동하려는 위치에서 머리 높이부터 아래로 레이를 쏨
// 길이 = 머리 높이 - stepOffset
//   -> 발 + stepOffset 보다 높고 머리보다 낮은 곳에 면이 있으면 맞음
//   -> 올라갈 수 없는 높이의 물체 = 막힘
// 계단처럼 stepOffset 이하의 턱은 이 구간에 안 들어와서 막히지 않음
// -------------------------------------------------
bool CharacterController::IsBlocked(const XMFLOAT3& footPosition) const
{
    Physics* physics = FindPhysics();
    if (!physics)
        return false;

    float checkLength = m_ObstacleCheckHeight - m_StepOffset;
    if (checkLength <= 0.0f)
        return false;

    Ray ray;
    ray.origin = { footPosition.x, footPosition.y + m_ObstacleCheckHeight, footPosition.z };
    ray.direction = { 0.0f, -1.0f, 0.0f };

    RaycastHit hit;
    return physics->Raycast(ray, checkLength, hit, m_GroundMask);
}

// -------------------------------------------------
// 이동 + 바닥 처리
// -------------------------------------------------
void CharacterController::Move(const XMFLOAT3& motion, float deltaTime)
{
    Transform& transform = gameObject->transform;
    XMFLOAT3 position = transform.GetWorldPosition();

    // 1. 수평 이동 (장애물 검사)
    //    전체 이동이 막히면 x만, z만 따로 시도 -> 벽을 따라 미끄러지듯 이동
    if (motion.x != 0.0f || motion.z != 0.0f)
    {
        float footY = position.y + m_FootOffset;

        XMFLOAT3 both = { position.x + motion.x, footY, position.z + motion.z };
        XMFLOAT3 onlyX = { position.x + motion.x, footY, position.z };
        XMFLOAT3 onlyZ = { position.x,            footY, position.z + motion.z };

        if (!IsBlocked(both))
        {
            position.x += motion.x;
            position.z += motion.z;
        }
        else if (motion.x != 0.0f && !IsBlocked(onlyX))
        {
            position.x += motion.x;
        }
        else if (motion.z != 0.0f && !IsBlocked(onlyZ))
        {
            position.z += motion.z;
        }
        // 셋 다 막히면 수평 이동 없음 (제자리)
    }

    // 2. 이번 프레임에 아래로 내려갈 수 있는 거리
    //    공중  : 떨어지는 속도 x dt
    //    땅 위 : snapDistance (계단 내려갈 때 바닥에 붙도록)
    float fallDistance = -m_VelocityY * deltaTime;   // 떨어질 때 양수
    if (fallDistance < 0.0f)
        fallDistance = 0.0f;

    float downReach = m_IsGrounded
        ? fmaxf(m_SnapDistance, fallDistance)
        : fallDistance;

    // 3. 바닥 찾기
    XMFLOAT3 foot = { position.x, position.y + m_FootOffset, position.z };

    RaycastHit hit;

    if (ProbeGround(foot, downReach, hit))
    {
        // 바닥 발견 : 발을 바닥 높이에 맞춤
        //   바닥이 발보다 위 (계단 윗칸) -> 올라감
        //   바닥이 발 바로 아래          -> 착지 / 붙음
        position.y = hit.point.y - m_FootOffset;

        m_VelocityY = 0.0f;
        m_IsGrounded = true;
        m_GroundHit = hit;
    }
    else
    {
        // 바닥 없음 : 공중, 이번 프레임만큼 떨어짐
        position.y -= fallDistance;
        m_IsGrounded = false;
    }

    // 4. 최종 위치 적용 (위치는 여기서만 바뀜)
    transform.SetWorldPosition(position);
}


Physics* CharacterController::FindPhysics() const
{
    if (m_Physics)
        return m_Physics;

    Scene* scene = gameObject->GetScene();
    return scene ? scene->GetPhysics() : nullptr;
}

void CharacterController::GetProperties(PropertyList& props)
{
    props.Float("Max Fall Speed", &m_MaxFallSpeed, 1.0f, 0.0f, 10000.0f);
    props.Float("Step Offset", &m_StepOffset, 0.1f, 0.0f, 1000.0f);
    props.Float("Snap Distance", &m_SnapDistance, 0.1f, 0.0f, 1000.0f);
    props.Float("Foot Offset", &m_FootOffset, 0.1f, -1000.0f, 1000.0f);
    props.Float("Obstacle Check Height", &m_ObstacleCheckHeight, 1.0f, 1.0f, 10000.0f);
}

REGISTER_COMPONENT(CharacterController);