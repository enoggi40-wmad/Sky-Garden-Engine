#include "PlayerController.h"

#include "GameObject.h"
#include "Animator.h"
#include "DirectInputClass.h"
#include "CharacterController.h"
#include "PropertyList.h"
#include "ComponentFactory.h"

#include <Windows.h>
#include <cmath>
#include <algorithm>

using namespace DirectX;

PlayerController::PlayerController(
    GameObject* ownerObject,
    const Transform* cameraTransform)
    : Component(ownerObject),
    m_Camera(cameraTransform)
{
}

void PlayerController::SetClips(int idle, int walk, int run, int jump)
{
    m_IdleClip = idle;
    m_WalkClip = walk;
    m_RunClip = run;
    m_JumpClip = jump;
}

void PlayerController::SetSpeeds(float walkSpeed, float runSpeed, float turnSpeed)
{
    m_WalkSpeed = walkSpeed;
    m_RunSpeed = runSpeed;
    m_TurnSpeed = turnSpeed;
}

// 각도 차이를 -180 ~ 180으로 정리 (359도 -> -1도)
static float WrapAngle(float degrees)
{
    while (degrees > 180.0f)  degrees -= 360.0f;
    while (degrees < -180.0f) degrees += 360.0f;
    return degrees;
}

void PlayerController::Update(float deltaTime)
{
    Transform& transform = gameObject->transform;
    Animator* animator = gameObject->GetComponent<Animator>();
    auto& input = DirectInputClass::Get();

    // 처음 한 번 : Scene에서 설정한 Yaw를 시작 방향으로 사용
    if (!m_YawInitialized)
    {
        m_Yaw = transform.GetLocalEulerAngles().y;
        m_YawInitialized = true;
    }

    // -------------------------------------------------
    // 1. 입력
    // -------------------------------------------------
    float inputX = 0.0f;   // A / D : 회전
    float inputZ = 0.0f;   // W / S : 앞뒤

    if (input.IsKeyDown(DIK_W)) inputZ += 1.0f;
    if (input.IsKeyDown(DIK_S)) inputZ -= 1.0f;
    if (input.IsKeyDown(DIK_D)) inputX += 1.0f;
    if (input.IsKeyDown(DIK_A)) inputX -= 1.0f;

    bool isRunning = input.IsKeyDown(DIK_LSHIFT);

    bool jumpKey = input.IsKeyDown(DIK_SPACE);
    bool jumpPressed = jumpKey && !m_PrevJumpKey;   // 누른 순간만
    m_PrevJumpKey = jumpKey;

    bool isMoving = (inputX != 0.0f || inputZ != 0.0f);

    // -------------------------------------------------
    // 2. A / D : 제자리 회전 (자식 카메라도 같이 돎)
    // -------------------------------------------------
    if (inputX != 0.0f)
    {
        m_Yaw = WrapAngle(m_Yaw + inputX * m_TurnSpeed * deltaTime);
        transform.SetLocalEulerAngles({ 0.0f, m_Yaw, 0.0f });
    }

    // -------------------------------------------------
    // 3. W / S : 바라보는 방향(Forward = 얼굴)으로 앞뒤 이동량 계산
    //    입력이 없어도 (0, 0, 0)으로 매 프레임 Move를 불러야
    //    중력과 바닥 처리가 계속 된다
    // -------------------------------------------------
    XMFLOAT3 movement = { 0.0f, 0.0f, 0.0f };

    if (inputZ != 0.0f)
    {
        XMFLOAT3 f = transform.Forward();
        XMVECTOR forward = XMVector3Normalize(XMVectorSet(f.x, 0.0f, f.z, 0.0f));

        float speed = isRunning ? m_RunSpeed : m_WalkSpeed;

        XMStoreFloat3(&movement, forward * inputZ * speed * deltaTime);
    }

    // -------------------------------------------------
    // 4. 실제 이동
    //    CharacterController가 있으면 : 중력 + 바닥 처리
    //    없으면                       : 기존처럼 그냥 이동 (중력 없음)
    // -------------------------------------------------
    CharacterController* controller =
        gameObject->GetComponent<CharacterController>();

    if (controller)
    {
        controller->ApplyGravity(deltaTime);      // 1. 중력 (속도만)
        controller->Move(movement, deltaTime);    // 2. 이동 + 바닥
    }
    else if (inputZ != 0.0f)
    {
        transform.TranslateWorld(movement);
    }

    // -------------------------------------------------
    // 5. 클립
    // -------------------------------------------------
    if (!animator)
        return;

    if (isMoving)
    {
        // 회전만 할 때는 걷기, 앞으로 + Shift일 때만 달리기
        animator->Play((isRunning && inputZ > 0.0f) ? m_RunClip : m_WalkClip);
    }
    else
    {
        bool isJumping =
            animator->GetCurrentClip() == m_JumpClip && animator->IsPlaying();

        if (jumpPressed)
            animator->Play(m_JumpClip, false);   // 한 번만 재생
        else if (!isJumping)
            animator->Play(m_IdleClip);          // 점프가 끝나면 Idle로
    }
}


void PlayerController::GetProperties(PropertyList& props)
{
    props.Float("Walk Speed", &m_WalkSpeed, 1.0f, 0.0f, 5000.0f);
    props.Float("Run Speed", &m_RunSpeed, 1.0f, 0.0f, 5000.0f);
    props.Float("Turn Speed (deg/s)", &m_TurnSpeed, 1.0f, 0.0f, 2000.0f);

    // Animator 클립 번호
    props.Int("Idle Clip", &m_IdleClip);
    props.Int("Walk Clip", &m_WalkClip);
    props.Int("Run Clip", &m_RunClip);
    props.Int("Jump Clip", &m_JumpClip);
}

REGISTER_COMPONENT(PlayerController);
