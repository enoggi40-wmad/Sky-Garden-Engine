#pragma once

#include <string>
#include <vector>
#include <DirectXMath.h>

class Transform;

// =====================================================
// PropertyList
// 컴포넌트가 "Inspector에 보여줄 변수"를 알려주는 목록 (Unity [SerializeField] 역할)
// - 이름 + 타입 + 변수 주소만 담음. ImGui, JSON을 모름
// - Inspector(8단계)는 이 목록으로 칸을 자동으로 그리고
//   씬 저장(10단계)은 같은 목록으로 값을 자동으로 쓰고 읽는다
// =====================================================

enum class PropertyType
{
    Float,
    Int,
    Bool,
    Float3,
    Color,    // XMFLOAT4 (RGBA)
    Object    // Transform* (Hierarchy에서 끌어다 놓기)
};

struct Property
{
    std::string name;
    PropertyType type;
    void* value;          // 컴포넌트 멤버 변수의 주소

    float speed = 0.1f;   // 드래그 속도
    float min = 0.0f;     // min == max 이면 제한 없음
    float max = 0.0f;
};

class PropertyList
{
public:
    void Float(const char* name, float* value, float speed = 0.1f, float min = 0.0f, float max = 0.0f)
    {
        Add(name, PropertyType::Float, value, speed, min, max);
    }

    void Int(const char* name, int* value, int min = 0, int max = 0)
    {
        Add(name, PropertyType::Int, value, 1.0f, (float)min, (float)max);
    }

    void Bool(const char* name, bool* value)
    {
        Add(name, PropertyType::Bool, value);
    }

    void Float3(const char* name, DirectX::XMFLOAT3* value, float speed = 0.1f)
    {
        Add(name, PropertyType::Float3, value, speed);
    }

    void Color(const char* name, DirectX::XMFLOAT4* value)
    {
        Add(name, PropertyType::Color, value);
    }

    void Object(const char* name, Transform** value)
    {
        Add(name, PropertyType::Object, value);
    }

    const std::vector<Property>& GetAll() const { return m_Properties; }

private:
    void Add(const char* name, PropertyType type, void* value,
        float speed = 0.1f, float min = 0.0f, float max = 0.0f)
    {
        Property p;
        p.name = name;
        p.type = type;
        p.value = value;
        p.speed = speed;
        p.min = min;
        p.max = max;

        m_Properties.push_back(p);
    }

    std::vector<Property> m_Properties;
};