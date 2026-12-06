#pragma once
#include "Scene.h"

class ResourceManager;
class CameraComponent;
class Animator;

class SakuraScene : public Scene
{
public:
    SakuraScene();
    ~SakuraScene();

    void Initialize(ResourceManager* resourceManager) override;
    void Update(float deltaTime) override;

private:
    // 카메라는 포인터로 들고 있지 않고, 쓸 때 오브젝트 이름으로 찾는다 (Unity GameObject.Find)
    // 에디터에서 카메라를 Remove/Delete해도 지워진 주소를 쓰지 않게
    CameraComponent* FindCamera(const char* objectName) const;

    Animator* m_PlayerAnimator = nullptr;

};