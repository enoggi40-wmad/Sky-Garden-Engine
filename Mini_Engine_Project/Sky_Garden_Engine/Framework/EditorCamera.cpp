#include "EditorCamera.h"

#include "imgui/imgui.h"

#include <algorithm>
#include <cmath>

using namespace DirectX;

XMMATRIX EditorCamera::GetRotationMatrix() const
{
    return XMMatrixRotationRollPitchYaw(
        XMConvertToRadians(m_Pitch),
        XMConvertToRadians(m_Yaw),
        0.0f);
}

void EditorCamera::Update(float deltaTime)
{
    ImGuiIO& io = ImGui::GetIO();

    // 1. 회전 (마우스 이동량)
    m_Yaw += io.MouseDelta.x * m_RotateSpeed;
    m_Pitch += io.MouseDelta.y * m_RotateSpeed;
    m_Pitch = std::clamp(m_Pitch, -89.0f, 89.0f);

    // 2. 이동 방향 (카메라 기준 앞, 오른쪽 / 월드 기준 위)
    XMMATRIX rotation = GetRotationMatrix();

    XMVECTOR forward = XMVector3TransformNormal(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR right = XMVector3TransformNormal(XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f), rotation);
    XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    XMVECTOR move = XMVectorZero();

    if (ImGui::IsKeyDown(ImGuiKey_W)) move += forward;
    if (ImGui::IsKeyDown(ImGuiKey_S)) move -= forward;
    if (ImGui::IsKeyDown(ImGuiKey_D)) move += right;
    if (ImGui::IsKeyDown(ImGuiKey_A)) move -= right;
    if (ImGui::IsKeyDown(ImGuiKey_E)) move += up;
    if (ImGui::IsKeyDown(ImGuiKey_Q)) move -= up;

    float speed = m_MoveSpeed * (io.KeyShift ? 3.0f : 1.0f) * deltaTime;

    XMVECTOR position = XMLoadFloat3(&m_Position);
    position += move * speed;
    XMStoreFloat3(&m_Position, position);
}

void EditorCamera::LookFrom(const XMFLOAT3& position, const XMFLOAT3& forward)
{
    m_Position = position;

    // forward 벡터에서 Yaw, Pitch 역계산
    // RollPitchYaw 기준: forward = (cos(p)sin(y), -sin(p), cos(p)cos(y))
    float clampedY = std::clamp(forward.y, -1.0f, 1.0f);

    m_Yaw = XMConvertToDegrees(std::atan2(forward.x, forward.z));
    m_Pitch = XMConvertToDegrees(-std::asin(clampedY));

    m_Aligned = true;
}

CameraData EditorCamera::GetCameraData(float aspectRatio, float nearZ, float farZ) const
{
    XMMATRIX rotation = GetRotationMatrix();

    XMVECTOR forward = XMVector3TransformNormal(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), rotation);
    XMVECTOR up = XMVector3TransformNormal(XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f), rotation);
    XMVECTOR position = XMLoadFloat3(&m_Position);

    CameraData camera;
    camera.viewMatrix = XMMatrixLookToLH(position, forward, up);
    camera.projectionMatrix = XMMatrixPerspectiveFovLH(XM_PI / 4.0f, aspectRatio, nearZ, farZ);
    camera.position = m_Position;
    XMStoreFloat3(&camera.forward, forward);

    return camera;
}