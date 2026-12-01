#include "PlayerController.h"

#include "GameObject.h"
#include "Animator.h"
#include "DirectInputClass.h"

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
    // 3. W / S : 바라보는 방향(Forward = 얼굴)으로 앞뒤 이동
    // -------------------------------------------------
    if (inputZ != 0.0f)
    {
        XMFLOAT3 f = transform.Forward();
        XMVECTOR forward = XMVector3Normalize(XMVectorSet(f.x, 0.0f, f.z, 0.0f));

        float speed = isRunning ? m_RunSpeed : m_WalkSpeed;

        XMFLOAT3 movement;
        XMStoreFloat3(&movement, forward * inputZ * speed * deltaTime);
        transform.TranslateWorld(movement);
    }

    // -------------------------------------------------
    // 4. 클립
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
