#pragma once

class GameObject;
class PropertyList;

// 모든 Component들의 부모 클래스
class Component
{
public:

    // 생성자
    Component(GameObject* ownerObject);

    // 부모 클래스로 사용할 예정이므로 virtual 소멸자
    virtual ~Component();

    // 초기화 함수
    virtual void Initialize();

    // 매 프레임 실행되는 함수
    virtual void Update(float deltaTime);

    // 이 Component가 붙어있는 GameObject를 반환
    GameObject* GetGameObject() const;


    // Inspector에 보여줄 변수 목록 (Unity [SerializeField]). 기본은 없음
    virtual void GetProperties(PropertyList& props) {}

    // Inspector에서 값이 바뀐 직후 호출 (Unity OnValidate)
    // 값 범위 정리, 다른 시스템에 반영 등을 여기서
    virtual void OnValidate() {}

protected:

    // 이 Component가 붙어있는 실제 GameObject
    GameObject* gameObject;
};