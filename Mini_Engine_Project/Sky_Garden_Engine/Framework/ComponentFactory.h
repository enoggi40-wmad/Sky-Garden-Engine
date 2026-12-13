#pragma once

#include <string>
#include <vector>
#include <map>

class Component;
class GameObject;

// =====================================================
// ComponentFactory
// "이름 -> 만드는 함수" 표 (C++엔 리플렉션이 없어서 직접 등록)
// - 각 컴포넌트가 자기 .cpp에서 REGISTER_COMPONENT로 스스로 등록
//   -> 엔진/에디터는 사용자 컴포넌트 이름을 몰라도 됨
// - 에디터 Add Component(8단계), 씬 불러오기(10단계)에서 사용
// =====================================================
class ComponentFactory
{
public:
    // GameObject에 컴포넌트를 만들어 붙이고 돌려주는 함수
    using CreateFunc = Component* (*)(GameObject* gameObject);

    static void Register(const std::string& name, CreateFunc func);

    // 이름으로 만들어 붙이기. 없는 이름이면 nullptr
    static Component* Create(const std::string& name, GameObject* gameObject);

    // 등록된 이름 목록 (가나다/알파벳 순)
    static std::vector<std::string> GetNames();

private:
    // 함수 안 static : 처음 불릴 때 만들어짐
    // (전역 static끼리는 생성 순서가 보장되지 않으므로)
    static std::map<std::string, CreateFunc>& GetTable();
};

// 전역 static 객체의 생성자에서 등록 -> main() 전에 실행됨
struct ComponentRegistrar
{
    ComponentRegistrar(const char* name, ComponentFactory::CreateFunc func)
    {
        ComponentFactory::Register(name, func);
    }
};

// 사용법 : 컴포넌트 .cpp 맨 아래에 REGISTER_COMPONENT(Floater);
// #Type = 이름을 글자로 ("Floater"), 
// ##Type = 변수 이름에 붙이기
// 조건 : Type(GameObject*) 생성자로 만들 수 있어야 함 (나머지 인자는 기본값)
// static  ComponentRegistrar  s_ComponentRegistrar_Floater  ("Floater", 람다);
//            ^ 타입             ^ 변수 이름 (통째로 하나)    ^ 생성자 인자
#define REGISTER_COMPONENT(Type)                                        \
    static ComponentRegistrar s_ComponentRegistrar_##Type(#Type,        \
        []                                                              \
        (GameObject* gameObject)                                        \
        -> Component*                                                   \
        {return gameObject->AddComponent<Type>();})                     \
                               
        