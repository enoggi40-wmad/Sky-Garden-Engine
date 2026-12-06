#include "PointLight.h"
#include "GameObject.h"
#include "Transform.h"
#include "ComponentFactory.h"

#include <algorithm>

using namespace DirectX;

PointLight::PointLight(GameObject* owner)
    : Light(owner)
{
}

XMFLOAT3 PointLight::GetPosition() const
{
    return gameObject->transform.GetWorldPosition();
}

void PointLight::SetRange(float range)
{
    m_Range = std::max(0.0f, range);
}

float PointLight::GetRange() const
{
    return m_Range;
}

void PointLight::SetAttenuation(const XMFLOAT3& attenuation)
{
    m_Attenuation = attenuation;
}

XMFLOAT3 PointLight::GetAttenuation() const
{
    return m_Attenuation;
}

void PointLight::GetProperties(PropertyList& props)
{
    Light::GetProperties(props);   // 부모 것 (Color, Intensity) 먼저
    props.Float("Range", &m_Range, 0.5f, 0.0f, 10000.0f);
    props.Float3("Attenuation (C, L, Q)", &m_Attenuation, 0.001f);
}

REGISTER_COMPONENT(PointLight);

