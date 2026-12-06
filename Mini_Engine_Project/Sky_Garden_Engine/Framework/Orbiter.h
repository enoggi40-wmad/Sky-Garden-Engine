#pragma once

#include "Component.h"

class Transform;

class Orbiter : public Component
{
public:
    Orbiter(
        GameObject* ownerObject,
        Transform* center = nullptr,
        float radius = 10.0f,
        float speed = 1.0f,
        float startAngle = 0.0f
    );

    void Update(float deltaTime) override;
    void GetProperties(PropertyList& props) override;


    float GetRadius() const { return m_Radius; }
    void SetRadius(float radius) { m_Radius = radius; }

    float GetSpeed() const { return m_Speed; }
    void SetSpeed(float speed) { m_Speed = speed; }

private:
    Transform* m_Center;
    float m_Radius;
    float m_Speed;
    float m_Angle = 0.0f;
};