#include "ComponentFactory.h"

std::map<std::string, ComponentFactory::CreateFunc>& ComponentFactory::GetTable()
{
    static std::map<std::string, CreateFunc> table;
    return table;
}

void ComponentFactory::Register(const std::string& name, CreateFunc func)
{
    if (func)
    {
        GetTable()[name] = func;
    }
}

Component* ComponentFactory::Create(const std::string& name, GameObject* gameObject)
{
    if (!gameObject)
        return nullptr;

    auto it = GetTable().find(name);

    if (it == GetTable().end())
        return nullptr;

    return it->second(gameObject);
}

std::vector<std::string> ComponentFactory::GetNames()
{
    std::vector<std::string> names;

    // std::map은 키 순서로 정렬돼 있어서 메뉴도 정렬돼 나옴
    for (const auto& pair : GetTable())
    {
        names.push_back(pair.first);
    }

    return names;
}