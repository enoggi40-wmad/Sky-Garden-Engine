
#pragma once

#include "Component.h"

class Floater : public Component
{
public:
    /// <summary>
    /// 진폭, 속도, 시작
    /// </summary>
    /// <param name="ownerObject"></param>
    /// <param name="amplitude"></param>
    /// <param name="speed"></param>
    /// <param name="startPhase"></param>
    Floater(
        GameObject* ownerObject,
        float amplitude,
        float speed,
        float startPhase = 0.0f
    );

    void Update(float deltaTime) override;

private:
    float m_Amplitude;
    float m_Speed;
    float m_Time;
    float m_StartPhase;
    float m_StartY;
};
