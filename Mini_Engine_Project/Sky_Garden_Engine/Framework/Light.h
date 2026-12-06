#pragma once

#include "Component.h"
#include <DirectXMath.h>
#include "PropertyList.h"

class GameObject;

class Light : public Component
{
public:
	Light(GameObject* owner)
		: Component(owner)
	{

	}

	virtual ~Light() = default;

	void SetDiffuseColor(const DirectX::XMFLOAT4& color) 
	{ 
		m_DiffuseColor = color; 
	}

	DirectX::XMFLOAT4 GetDiffuseColor() const 
	{ 
		return m_DiffuseColor; 
	}

	void SetIntensity(float intensity)
	{
		m_Intensity = intensity;
	}

	float GetIntensity() const 
	{
		return m_Intensity;
	}

	// 자식(Point, Spot, Directional)이 공통으로 쓰는 값
	void GetProperties(PropertyList& props) override
	{
		props.Color("Color", &m_DiffuseColor);
		props.Float("Intensity", &m_Intensity, 0.01f, 0.0f, 100.0f);
	}

protected:
	DirectX::XMFLOAT4 m_DiffuseColor = { 1.0f, 1.0f, 1.0f, 1.0f };

	float m_Intensity = 1.0f;
};