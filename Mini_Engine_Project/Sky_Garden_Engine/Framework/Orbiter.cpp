#include "Orbiter.h"
#include "GameObject.h"
#include "Transform.h"
#include "PropertyList.h"
#include "ComponentFactory.h"

using namespace DirectX;

Orbiter::Orbiter(
    GameObject* ownerObject,
    Transform* center,
    float radius,
    float speed,
    float startAngle)
    : Component(ownerObject),
    m_Center(center),
    m_Radius(radius),
    m_Speed(speed),
    m_Angle(startAngle)
{
}

void Orbiter::Update(float deltaTime)
{
    if (!m_Center)
        return;

    m_Angle += m_Speed * deltaTime;

    gameObject->transform.SetPositionAround(
        m_Center->GetWorldPosition(),
        { 0.0f, 1.0f, 0.0f },
        m_Radius,
        m_Angle
    );
}

void Orbiter::GetProperties(PropertyList& props)
{
    props.Object("Center", &m_Center);
    props.Float("Radius", &m_Radius, 0.5f, 0.0f, 10000.0f);
    props.Float("Speed", &m_Speed, 0.05f);
}

REGISTER_COMPONENT(Orbiter);