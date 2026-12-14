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
    // ComponentFactory.cpp가 이 이름을 쓰고 있어서 남겨 둠
    // 아래 선언들은 이 별명 대신 원래 모양을 풀어서 씀
    using CreateFunc = Component * (*)(GameObject* gameObject);

    // func : "GameObject*를 받아 Component*를 돌려주는 함수"의 주소
    static void Register(const std::string& name, Component* (*func)(GameObject*));

    // 이름으로 만들어 붙이기. 없는 이름이면 nullptr
    static Component* Create(const std::string& name, GameObject* gameObject);

    // 등록된 이름 목록 (가나다/알파벳 순)
    static std::vector<std::string> GetNames();

private:
    // 함수 안 static : 처음 불릴 때 만들어짐
    // (전역 static끼리는 생성 순서가 보장되지 않으므로)
    // 표 = map<이름, 만드는 함수의 주소>
    static std::map<std::string, Component* (*)(GameObject*)>& GetTable();
};

// 전역 static 객체의 생성자에서 등록 -> main() 전에 실행됨
struct ComponentRegistrar
{
    ComponentRegistrar(const char* name, Component* (*func)(GameObject*))
    {
        ComponentFactory::Register(name, func);
    }
};

// 사용법 : 컴포넌트 .cpp 맨 아래에 REGISTER_COMPONENT(Floater);
// 람다 대신 이름 있는 함수를 만들고, 그 함수를 등록한다
//
// REGISTER_COMPONENT(Floater); 는 아래 두 덩어리로 바뀜
//
//   static Component* CreateComponent_Floater(GameObject* gameObject)
//   {
//       return gameObject->AddComponent<Floater>();
//   }
//   static ComponentRegistrar s_ComponentRegistrar_Floater("Floater", CreateComponent_Floater);
//
// #Type  = 이름을 글자로 ("Floater")
// ##Type = 변수/함수 이름에 붙이기 (CreateComponent_Floater, s_ComponentRegistrar_Floater)
// 조건 : Type(GameObject*) 생성자로 만들 수 있어야 함 (나머지 인자는 기본값)
#define REGISTER_COMPONENT(Type)                                                  \
    static Component* CreateComponent_##Type(GameObject* gameObject)              \
    {                                                                             \
        return gameObject->AddComponent<Type>();                                  \
    }                                                                             \
    static ComponentRegistrar s_ComponentRegistrar_##Type(#Type, CreateComponent_##Type)