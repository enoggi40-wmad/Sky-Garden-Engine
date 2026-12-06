#pragma once

#include "Component.h"
#include <Windows.h>

class GameObject;

class FreeCameraController : public Component
{
public:
    FreeCameraController(GameObject* owner);
    ~FreeCameraController();

    
    void Update(float deltaTime) override;

	void GetProperties(PropertyList& props) override;

private:
    // 카메라 회전각 (Degree)
    float m_Pitch = 0.0f;
    float m_Yaw = 0.0f;

    // Inspector에서 조절하는 값
    float m_MoveSpeed = 275.0f;          // 방향키 이동 속도 (월드 단위 / 초)
    float m_MouseSensitivity = 0.15f;    // 우클릭 회전 감도 (도 / 픽셀)
};