#pragma once

#include <string>

class Component;
class Scene;

// =====================================================
// ComponentInspector
// 컴포넌트가 GetProperties()로 알려준 변수 목록을 보고 Inspector 칸을 자동으로 그림
// - 컴포넌트는 ImGui를 모른다 / 사용자 컴포넌트를 추가해도 이 파일은 안 바뀐다
// - 엔진 내부 컴포넌트의 "값이 아닌" UI(버튼, 정보)만 여기서 따로 그림
// =====================================================
class ComponentInspector
{
public:
    // 컴포넌트 클래스 이름 ("Floater" 등)
    static std::string GetTypeName(const Component* component);

    // scene : Renderer 투명 토글처럼 Scene을 거쳐야 하는 변경에 필요
    static void Draw(Component* component, Scene* scene);
};