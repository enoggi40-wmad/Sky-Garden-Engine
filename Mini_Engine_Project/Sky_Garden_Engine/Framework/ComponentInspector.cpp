#include "ComponentInspector.h"

#include "imgui/imgui.h"

#include <typeinfo>
#include <DirectXMath.h>

#include "Scene.h"
#include "Component.h"
#include "PropertyList.h"
#include "GameObject.h"
#include "Transform.h"

// 엔진 내부 컴포넌트 : 값 목록 말고 추가 UI(버튼, 정보)가 필요한 것만
// 사용자 컴포넌트(Floater, Orbiter ...)는 여기에 include하지 않는다
#include "Renderer.h"
#include "MeshCollider.h"
#include "AudioSource.h"
#include "Animator.h"
#include "CameraComponent.h"
#include "DirectionalLight.h"

using namespace DirectX;

std::string ComponentInspector::GetTypeName(const Component* component)
{
    if (!component)
        return "";

    // RTTI : 실행 중에 실제 타입 이름 (MSVC는 "class Floater")
    std::string name = typeid(*component).name();

    const std::string prefix = "class ";

    if (name.compare(0, prefix.size(), prefix) == 0)
        name.erase(0, prefix.size());

    return name;
}

// ---------------- 변수 하나를 타입에 맞게 그리기 ----------------
// 반환 : 값이 바뀌었으면 true
static bool DrawProperty(const Property& p, GameObject* owner)
{
    const char* label = p.name.c_str();

    // min < max 일 때만 범위 제한. Ctrl+클릭 직접 입력도 막음
    bool hasRange = p.min < p.max;
    ImGuiSliderFlags flags = hasRange ? ImGuiSliderFlags_AlwaysClamp : 0;

    switch (p.type)
    {
    case PropertyType::Float:
        return ImGui::DragFloat(label, (float*)p.value, p.speed, p.min, p.max, "%.3f", flags);

    case PropertyType::Int:
        if (hasRange)
            return ImGui::SliderInt(label, (int*)p.value, (int)p.min, (int)p.max, "%d", flags);
        return ImGui::DragInt(label, (int*)p.value);

    case PropertyType::Bool:
        return ImGui::Checkbox(label, (bool*)p.value);

    case PropertyType::Float3:
        return ImGui::DragFloat3(label, (float*)p.value, p.speed, 0.0f, 0.0f, "%.3f");

    case PropertyType::Color:
        return ImGui::ColorEdit3(label, (float*)p.value);

    case PropertyType::Object:
    {
        // Unity 오브젝트 칸처럼 Hierarchy에서 끌어다 놓기
        Transform** target = (Transform**)p.value;
        bool changed = false;

        if (*target)
        {
            XMFLOAT3 pos = (*target)->GetWorldPosition();
            ImGui::Text("%s: (%.1f, %.1f, %.1f)", label, pos.x, pos.y, pos.z);
        }
        else
        {
            ImGui::TextDisabled("%s: None (drag from Hierarchy)", label);
        }

        // 방금 그린 글자 위에 놓기를 받음 (Hierarchy가 "GAMEOBJECT"로 보냄)
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GAMEOBJECT"))
            {
                GameObject* dropped = *(GameObject**)payload->Data;

                // 자기 자신은 안 됨 (자기 주위를 돌 수 없음)
                if (dropped && dropped != owner)
                {
                    *target = &dropped->transform;
                    changed = true;
                }
            }

            ImGui::EndDragDropTarget();
        }

        ImGui::SameLine();
        ImGui::PushID(label);   // 같은 컴포넌트에 Object 칸이 여러 개여도 버튼이 안 겹치게

        if (ImGui::SmallButton("Clear"))
        {
            *target = nullptr;
            changed = true;
        }

        ImGui::PopID();

        return changed;
    }
    }

    return false;
}

// ---------------- 엔진 내부 컴포넌트의 추가 UI ----------------
// 반환 : 뭔가 그렸으면 true
static bool DrawEngineExtras(Component* component, Scene* scene)
{
    if (Renderer* renderer = dynamic_cast<Renderer*>(component))
    {
        // 투명은 RendererManager 목록을 다시 골라야 해서 Scene을 거침 (6단계)
        bool transparent = renderer->IsTransparent();

        if (ImGui::Checkbox("Transparent", &transparent) && scene)
            scene->SetRendererTransparent(renderer, transparent);

        ImGui::Text("Polygons: %d", renderer->GetPolygonCount());
        return true;
    }

    if (MeshCollider* mesh = dynamic_cast<MeshCollider*>(component))
    {
        ImGui::Text("Triangles: %d", mesh->GetTriangleCount());
        return true;
    }

    if (AudioSource* audio = dynamic_cast<AudioSource*>(component))
    {
        if (ImGui::Button("Play"))
            audio->Play();

        ImGui::SameLine();

        if (ImGui::Button("Stop"))
            audio->Stop();

        ImGui::SameLine();
        ImGui::TextDisabled(audio->IsPlaying() ? "(playing)" : "(stopped)");
        return true;
    }

    if (Animator* animator = dynamic_cast<Animator*>(component))
    {
        ImGui::Text("Clip: %d / %d", animator->GetCurrentClip(), animator->GetClipCount());
        return true;
    }

    if (CameraComponent* camera = dynamic_cast<CameraComponent*>(component))
    {
        // 전환은 Scene::SetActiveCamera를 거쳐야 해서 표시만
        ImGui::Text("Active: %s", camera->IsActive() ? "Yes" : "No");
        return true;
    }

    if (dynamic_cast<DirectionalLight*>(component))
    {
        ImGui::TextDisabled("Direction = Transform Rotation");
        return true;
    }

    return false;
}

void ComponentInspector::Draw(Component* component, Scene* scene)
{
    if (!component)
        return;

    // 1. 컴포넌트가 알려준 변수 목록 -> 자동으로 그림
    PropertyList props;
    component->GetProperties(props);

    bool changed = false;

    for (const Property& p : props.GetAll())
    {
        if (DrawProperty(p, component->GetGameObject()))
            changed = true;
    }

    // 값이 바뀌었으면 컴포넌트에게 알려줌 (Unity OnValidate)
    if (changed)
        component->OnValidate();

    // 2. 엔진 내부 컴포넌트의 버튼, 정보
    bool drewExtras = DrawEngineExtras(component, scene);

    if (props.GetAll().empty() && !drewExtras)
        ImGui::TextDisabled("(no editable fields)");
}