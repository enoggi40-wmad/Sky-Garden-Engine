#include "Rotator.h"
#include "GameObject.h"
#include "ComponentFactory.h"
#include "PropertyList.h"

void Rotator::Update(float deltaTime)
{
    // 로컬 Y축으로 지속 회전
    gameObject->transform.Rotate({
		m_Axis.x* speed* deltaTime,
		m_Axis.y* speed* deltaTime, 
		m_Axis.z* speed* deltaTime
        });
}

void Rotator::GetProperties(PropertyList& props)
{
    props.Float("Speed (rad/s)", &speed, 0.05f);
    props.Float3("Axis", &m_Axis, 0.1f);
}

REGISTER_COMPONENT(Rotator);
