#pragma once

#include "Component.h"
#include <DirectXMath.h>

class Rotator : public Component
{
public:
    Rotator(
        GameObject* ownerObject, 
        float rotateSpeed = 1.0f
    )
        : Component(ownerObject),
        speed(rotateSpeed)
    {
    }

    void Update(float deltaTime) override;
    void GetProperties(PropertyList& props) override;

    // 회전 속도 변경
    void SetSpeed(float newSpeed)
    {
        speed = newSpeed;
    }

    // 현재 회전 속도 확인
    float GetSpeed() const
    {
        return speed;
    }

private:
    float speed;
	DirectX::XMFLOAT3 m_Axis = { 0.0f, 1.0f, 0.0f };
};