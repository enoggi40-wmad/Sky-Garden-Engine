#pragma once

#include <DirectXMath.h>
#include "CameraData.h"

// =====================================================
// EditorCamera
// Scene 창 전용 카메라 (GameObject가 아님)
// - Hierarchy에 안 나오고, 씬을 다시 로드해도 위치 유지
// - 게임 입력(DirectInput)이 아니라 ImGui 입력으로 움직임
// =====================================================
class EditorCamera
{
public:
    // Scene 창에서 우클릭 중일 때만 호출
    // 우클릭 드래그: 회전 / WASD: 이동 / Q,E: 아래,위 / Shift: 빠르게
    void Update(float deltaTime);

    // 다른 카메라(게임 카메라) 위치와 방향으로 맞추기
    void LookFrom(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT3& forward);

    CameraData GetCameraData(float aspectRatio, float nearZ, float farZ) const;

    bool HasBeenAligned() const { return m_Aligned; }

    // 다른 씬을 열었을 때 그 씬의 게임 카메라 위치로 다시 맞추게 함
    void ResetAlignment() { m_Aligned = false; }

private:
    // 회전 행렬 (Pitch, Yaw 순서는 FreeCameraController와 같은 규칙)
    DirectX::XMMATRIX GetRotationMatrix() const;

private:
    DirectX::XMFLOAT3 m_Position = { 0.0f, 100.0f, -300.0f };
    float m_Yaw = 0.0f;     // 도 단위
    float m_Pitch = 0.0f;   // 도 단위

    float m_MoveSpeed = 275.0f;     // FreeCameraController와 같은 속도
    float m_RotateSpeed = 0.15f;    // 마우스 감도

    bool m_Aligned = false;
};