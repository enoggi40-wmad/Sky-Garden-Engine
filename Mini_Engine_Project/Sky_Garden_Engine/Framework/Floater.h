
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
        float amplitude =5.0f,
        float speed = 1.0f,
        float startPhase = 0.0f
    );

    void Update(float deltaTime) override;
    void GetProperties(PropertyList& props) override;


    float GetAmplitude() const { return m_Amplitude; }
    void SetAmplitude(float amplitude) { m_Amplitude = amplitude; }

    float GetSpeed() const { return m_Speed; }
    void SetSpeed(float speed) { m_Speed = speed; }

private:
    float m_Amplitude;
    float m_Speed;
    float m_Time;
    float m_StartPhase;
    float m_StartY;
};
