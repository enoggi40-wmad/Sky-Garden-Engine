#include "SakuraScene.h"

#include "ModelRenderer.h"
#include "BillboardRenderer.h"
#include "ResourceManager.h"
#include "modelclass.h"
#include "Rotator.h"
#include "Orbiter.h"
#include "Floater.h"
#include "GameObject.h"
#include "CameraComponent.h"
#include "SkyBoxRenderer.h"
#include "FreeCameraController.h"
#include "InputController.h"
#include <Windows.h>
#include <cmath>
#include <string>
#include <cstdio>
#include "Material.h"
#include "DirectionalLight.h"
#include "PointLight.h"
#include "SpotLight.h"
#include "PlayerController.h"

#include "SkinnedModelClass.h"
#include "SkinnedModelRenderer.h"
#include "Animator.h"

#include "MeshCollider.h"
#include "CharacterController.h"
#include "AudioSource.h"

SakuraScene::SakuraScene()
{
}

SakuraScene::~SakuraScene()
{
}

void SakuraScene::Update(float deltaTime)
{
    // 기존 GameObject / Component들의 Update 실행
    Scene::Update(deltaTime);

    // 1, 2, 3번 키 : 카메라 전환
    // 누를 때마다 이름으로 찾음. 지워졌으면 nullptr이라 아무 일도 안 생김
    CameraComponent* camera = nullptr;

    if (GetAsyncKeyState('1') & 0x8000)
        camera = FindCamera("MainCamera");

    if (GetAsyncKeyState('2') & 0x8000)
        camera = FindCamera("CutsceneCamera");

    if (GetAsyncKeyState('3') & 0x8000)
        camera = FindCamera("PlayerCamera");

    if (camera)
        SetActiveCamera(camera);
}

// 이 씬에서 objectName인 오브젝트의 CameraComponent (없으면 nullptr)
CameraComponent* SakuraScene::FindCamera(const char* objectName) const
{
    for (GameObject* object : GetGameObjects())
    {
        if (object->GetName() == objectName)
            return object->GetComponent<CameraComponent>();
    }

    return nullptr;
}

void SakuraScene::Initialize(ResourceManager* resourceManager)
{

    // =====================================================
    // 기본 조명
    // =====================================================
    SetAmbientColor({
    0.1f, 0.1f, 0.1f, 1.0f
        });

    GameObject* sunObject = new GameObject("SunLight");

    sunObject->transform.SetLocalEulerAngles({
        45.0f, -30.0f, 0.0f
        });

    DirectionalLight* sun =
        sunObject->AddComponent<DirectionalLight>();

    sun->SetDiffuseColor({
        0.5f, 0.5f, 0.5f, 1.0f
        });

    sun->SetIntensity(1.2f);

    AddGameObject(sunObject);

    // =====================================================
    // SkyBox
    // =====================================================

    GameObject* sky =
        new GameObject("skymap_Night");

    SkyBoxRenderer* skyRenderer =
        sky->AddComponent<SkyBoxRenderer>(
            resourceManager->GetCubeMap("skymap_Night")
        );

    bool result =
        skyRenderer->Initialize(
            resourceManager->GetDevice()
        );

    if (!result)
    {
        MessageBox(
            NULL,
            L"SkyBoxRenderer Initialize Failed",
            L"SkyBox Error",
            MB_OK
        );

        delete sky;
        return;
    }

    AddGameObject(sky);

    // =====================================================
    // Main Camera
    // =====================================================
    GameObject* mainCamera = new GameObject("MainCamera");

    mainCamera->transform.SetWorldPosition({
        0.0f,
        -30.0f,
        -180.0f
        });

    mainCamera->transform.SetLocalEulerAngles({
        0.0f, 0.0f, 0.0f
        });

    CameraComponent* mainCameraComponent =
        mainCamera->AddComponent<CameraComponent>();
    mainCamera->AddComponent<FreeCameraController>();


    SetActiveCamera(mainCameraComponent);

    AddGameObject(mainCamera);

    // =====================================================
    // CutScene Camera
    // =====================================================
    GameObject* cutsceneCamera = new GameObject("CutsceneCamera");

    cutsceneCamera->transform.SetWorldPosition({
        -900.0f,
        600.0f,
        -400.0f
        });

    cutsceneCamera->transform.SetLocalEulerAngles({
        30.0f, 47.0f, 0.0f
        });

    cutsceneCamera->AddComponent<CameraComponent>();
    cutsceneCamera->AddComponent<FreeCameraController>();

    AddGameObject(cutsceneCamera);



    // =====================================================
    // Player Character
    // =====================================================

    SkinnedModelClass* characterModel = new SkinnedModelClass;

    if (characterModel->Initialize(
        resourceManager->GetDevice(),
        L"./data/Sakura/Character/Character_Idle.fbx"))
    {
        Material* characterMaterial = CreateMaterial();

        characterMaterial->SetLightingModel(LightingModel::Phong);

        characterMaterial->SetDiffuseTexture(
            resourceManager->LoadTexture(
                "CharacterTexture",
                L"./data/Sakura/Character/Character_Maiden_d.dds"
            )
        );

        characterMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

        GameObject* player = new GameObject("Player");

        player->transform.SetWorldPosition({ 0.0f, 0.0f, 0.0f });   // 위에서 떨어져서 바닥에 착지 (기존 -70)
        player->transform.SetWorldScale({ 30.0f, 30.0f, 30.0f });
        player->transform.SetLocalEulerAngles({ 0.0f, 0.0f, 0.0f });

        
        player->AddComponent<SkinnedModelRenderer>(
            characterModel,
            characterMaterial
        );

        // 애니메이션 (클립 번호는 추가한 순서)
        Animator* animator =
            player->AddComponent<Animator>(characterModel);

        animator->AddClips(L"./data/Sakura/Character/Character_Idle.fbx");       // 0
        animator->AddClips(L"./data/Sakura/Character/Character_Walking.fbx");    // 1
        animator->AddClips(L"./data/Sakura/Character/Character_Running.fbx");    // 2
        animator->AddClips(L"./data/Sakura/Character/Character_HappyJump.fbx");  // 3

        animator->Play(0);   // Idle

        m_PlayerAnimator = animator;

        PlayerController* controller =
            player->AddComponent<PlayerController>(nullptr);


        controller->SetClips(0, 1, 2, 3);           // Idle, Walking, Running, HappyJump
        controller->SetSpeeds(60.0f, 110.0f, 180.0f); // 걷기, 달리기, 회전(도/초)

        // 중력 + 바닥 처리 (Scene이 소유한 Physics에 질의)
        CharacterController* characterController =
            player->AddComponent<CharacterController>(GetPhysics());

        characterController->SetStepOffset(12.5f);    // 이보다 낮은 턱은 올라감
        characterController->SetSnapDistance(1.0f);  // 계단 내려갈 때 바닥에 붙는 거리
        characterController->SetFootOffset(0.0f);     // 모델 원점이 발이면 0
        characterController->SetObstacleCheckHeight(50.0f); // 이 높이까지의 물체에 막힘

        AddGameObject(player);

        // PlayerCamera
        // 캐릭터 등 뒤 카메라 (Player 자식)
        GameObject* playerCamera = new GameObject("PlayerCamera");

        // 월드 좌표로 배치 : 캐릭터(0,-70,0) 뒤 150, 위 70
        playerCamera->transform.SetWorldPosition({ 0.0f, 70.0f, -150.0f });
        playerCamera->transform.SetLocalEulerAngles({ 15.0f, 0.0f, 0.0f });   // 살짝 내려다봄

        playerCamera->AddComponent<CameraComponent>();

        playerCamera->SetParent(player, true);   // 월드 위치 유지하며 자식으로
        AddGameObject(playerCamera);
    }
    else
    {
        delete characterModel;
        OutputDebugStringA("[SakuraScene] Character_Idle.fbx load failed\n");
    }




    // =====================================================
    // Sakura Orbiting SpotLight
    // =====================================================

    // 공전 중심
    GameObject* spotOrbitCenter =
        new GameObject("SpotOrbitCenter");

    spotOrbitCenter->transform.SetWorldPosition({
        0.0f, 250.0f, 0.0f
        });

    AddGameObject(spotOrbitCenter);

    // SpotLight GameObject
    GameObject* orbitSpotObject =
        new GameObject("OrbitSpotLight");

    orbitSpotObject->transform.SetWorldPosition({
        180.0f, 250.0f, 0.0f
        });

    // 바로 아래 방향을 비추도록 설정
    orbitSpotObject->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    // SpotLight
    SpotLight* orbitSpot =
        orbitSpotObject->AddComponent<SpotLight>();

    // 은은한 달빛
    orbitSpot->SetDiffuseColor({
        0.75f, 0.85f, 1.0f, 1.0f
        });

    orbitSpot->SetIntensity(5.5f);
    orbitSpot->SetRange(600.0f);

    orbitSpot->SetAttenuation({
        1.0f, 0.001f, 0.000005f
        });

    orbitSpot->SetInnerAngle(15.0f);
    orbitSpot->SetOuterAngle(30.0f);

    // 공전
    orbitSpotObject->AddComponent<Orbiter>(
        &spotOrbitCenter->transform,
        100.0f,  // 공전 반지름
        0.1f,    // 공전 속도
        0.0f     // 시작 각도
    );

    AddGameObject(orbitSpotObject);

    // =====================================================
    // Sakura Terrace
    // =====================================================

    ModelClass* sakuraterraceModel =
        resourceManager->GetModel("Sakura_Terrace");
    if (!sakuraterraceModel)
    {
        return;
    }

    // Material 생성
    Material* sakuraterraceMaterial = CreateMaterial();

    sakuraterraceMaterial->SetLightingModel(LightingModel::Phong);
    sakuraterraceMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    // =================================================
    // Multi-Texture (Alpha Mapping) : 원형광장 벚꽃 문양
    //
    // phongShader.hlsl 혼합 규칙:
    //   color = alpha * Diffuse(t0) + (1 - alpha) * Second(t1)
    //
    // Alpha Map 흰색(1) = 벚꽃 색상 (Diffuse)
    // Alpha Map 검정(0) = 기존 돌/아틀라스 (Second)
    // =================================================

    // Diffuse Texture : 벚꽃 색상 (분홍 틴트 아틀라스)
    sakuraterraceMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraPlazaColor",
            L"./data/Sakura/Sakura_Plaza_Color.dds"
        )
    );

    // Second Texture : 기존 Terrace 텍스처 (돌)
    sakuraterraceMaterial->SetSecondTexture(
        resourceManager->LoadTexture(
            "SakuraTerraceTexture",
            L"./data/Sakura/Sakura_Terrace.dds"
        )
    );

    // Alpha Map : 원형광장 벚꽃 문양 (흑백)
    sakuraterraceMaterial->SetAlphaMap(
        resourceManager->LoadTexture(
            "SakuraPlazaAlpha",
            L"./data/Sakura/Sakura_Plaza_Alpha.dds"
        )
    );

    // Light Map : 원형광장 조명 (중앙 밝음 -> 가장자리 그늘)
    // 기존 색상 * 라이트맵 (흰색 = 변화 없음)
    sakuraterraceMaterial->SetLightMap(
        resourceManager->LoadTexture(
            "SakuraTerraceLightMap",
            L"./data/Sakura/Sakura_Terrace_LightMap.dds"
        )
    );

    // 0 = 끔, 1 = 라이트맵 그대로
    sakuraterraceMaterial->SetLightMapIntensity(1.0f);

    // Normal Map
    sakuraterraceMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraTerraceNormal",
            L"./data/Sakura/Sakura_Terrace_Normal.dds"
        )
    );

    // GameObject 생성
    GameObject* sakuraterrace =
        new GameObject("Sakura_Terrace");

    // Transform
    sakuraterrace->transform.SetWorldPosition({
        0.0f, -50.0f, 0.0f
        });

    sakuraterrace->transform.SetLocalEulerAngles(
        { 90.0f, 0.0f, 180.0f }
    );

    sakuraterrace->transform.SetWorldScale({
        500.0f, 500.0f, 500.0f
        });

    // Renderer
    sakuraterrace->AddComponent<ModelRenderer>(
        sakuraterraceModel,
        sakuraterraceMaterial
    );

    // Collider : 모델 삼각형 그대로 (넓어서 Grid를 더 촘촘하게)
    // Transform 설정 뒤에 붙여야 그 위치/회전/스케일로 삼각형이 만들어짐
    MeshCollider* terraceCollider =
        sakuraterrace->AddComponent<MeshCollider>(sakuraterraceModel, 64);

    // Scene 등록
    AddGameObject(sakuraterrace);


    // =====================================================
    // Sakura Stairs (계단)
    // =====================================================

    ModelClass* sakurastairsModel =
        resourceManager->GetModel("Sakura_Stairs");

    if (!sakurastairsModel)
    {
        return;
    }

    Material* sakurastairsMaterial = CreateMaterial();

    sakurastairsMaterial->SetLightingModel(LightingModel::Phong);
    sakurastairsMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakurastairsMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraStairsTexture",
            L"./data/Sakura/Sakura_Stairs.dds"
        )
    );

    sakurastairsMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraStairsNormal",
            L"./data/Sakura/Sakura_Stairs_Normal.dds"
        )
    );

    GameObject* sakurastairs =
        new GameObject("Sakura_Stairs");

    sakurastairs->transform.SetWorldPosition({
        0.0f, -40.0f, 260.0f
        });

    sakurastairs->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    sakurastairs->transform.SetWorldScale({
        170.0f, 170.0f, 170.0f
        });

    sakurastairs->AddComponent<ModelRenderer>(
        sakurastairsModel,
        sakurastairsMaterial
    );

    // Collider : 계단 한 칸씩 밟고 올라감
    MeshCollider* stairsCollider =
        sakurastairs->AddComponent<MeshCollider>(sakurastairsModel, 32);

    AddGameObject(sakurastairs);

    // =====================================================
    // Sakura FlatRock(평평한 돌)
    // =====================================================

    ModelClass* sakuraflatrockModel =
        resourceManager->GetModel("Sakura_FlatRock");

    if (!sakuraflatrockModel)
    {
        return;
    }

    Material* sakuraflatrockMaterial = CreateMaterial();

    sakuraflatrockMaterial->SetLightingModel(LightingModel::Phong);
    sakuraflatrockMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakuraflatrockMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraFlatRockTexture",
            L"./data/Sakura/Sakura_FlatRock.dds"
        )
    );

    sakuraflatrockMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraFlatRockNormal",
            L"./data/Sakura/Sakura_FlatRock_Normal.dds"
        )
    );

    GameObject* sakuraflatrock =
        new GameObject("Sakura_FlatRock");

    sakuraflatrock->transform.SetWorldPosition({
        0.0f, -60.0f, 460.0f
        });

    sakuraflatrock->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    sakuraflatrock->transform.SetWorldScale({
        500.0f, 300.0f, 500.0f
        });

    sakuraflatrock->AddComponent<ModelRenderer>(
        sakuraflatrockModel,
        sakuraflatrockMaterial
    );

    // Collider
    sakuraflatrock->AddComponent<MeshCollider>(sakuraflatrockModel, 32);

    AddGameObject(sakuraflatrock);



    // =====================================================
    // Sakura Torii (도리이)
    // =====================================================

    ModelClass* sakuratoriiModel =
        resourceManager->GetModel("Sakura_Torii");

    if (!sakuratoriiModel)
    {
        return;
    }

    Material* sakuratoriiMaterial = CreateMaterial();

    sakuratoriiMaterial->SetLightingModel(LightingModel::Phong);
    sakuratoriiMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakuratoriiMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraToriiTexture",
            L"./data/Sakura/Sakura_Torii.dds"
        )
    );

    sakuratoriiMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraToriiNormal",
            L"./data/Sakura/Sakura_Torii_Normal.dds"
        )
    );

    GameObject* sakuratorii =
        new GameObject("Sakura_Torii");

    sakuratorii->transform.SetWorldPosition({
        0.0f, 45.0f, 350.0f
        });

    sakuratorii->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    sakuratorii->transform.SetWorldScale({
        150.0f, 150.0f, 150.0f
        });

    sakuratorii->AddComponent<ModelRenderer>(
        sakuratoriiModel,
        sakuratoriiMaterial
    );

    // Collider
    sakuratorii->AddComponent<MeshCollider>(sakuratoriiModel, 32);

    AddGameObject(sakuratorii);

    // =====================================================
    // Sakura FlatRock2(평평한 돌2)
    // =====================================================

    ModelClass* sakuraflatrockModel2 =
        resourceManager->GetModel("Sakura_FlatRock");

    if (!sakuraflatrockModel2)
    {
        return;
    }

    Material* sakuraflatrockMaterial2 = CreateMaterial();

    sakuraflatrockMaterial2->SetLightingModel(LightingModel::Phong);
    sakuraflatrockMaterial2->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakuraflatrockMaterial2->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraFlatRockTexture",
            L"./data/Sakura/Sakura_FlatRock.dds"
        )
    );

    sakuraflatrockMaterial2->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraFlatRockNormal",
            L"./data/Sakura/Sakura_FlatRock_Normal.dds"
        )
    );

    GameObject* sakuraflatrock2 =
        new GameObject("Sakura_FlatRock2");

    sakuraflatrock2->transform.SetWorldPosition({
        -460.0f, -60.0f, 500.0f
        });

    sakuraflatrock2->transform.SetLocalEulerAngles({
        90.0f, 45.0f, 0.0f
        });

    sakuraflatrock2->transform.SetWorldScale({
        500.0f, 300.0f, 530.0f
        });

    sakuraflatrock2->AddComponent<ModelRenderer>(
        sakuraflatrockModel2,
        sakuraflatrockMaterial2
    );

    // Collider
    sakuraflatrock2->AddComponent<MeshCollider>(sakuraflatrockModel2, 32);

    AddGameObject(sakuraflatrock2);

    // =====================================================
    // Sakura Bridge
    // =====================================================

    ModelClass* sakurabridgeModel =
        resourceManager->GetModel("Sakura_Bridge");

    if (!sakurabridgeModel)
    {
        return;
    }

    // Material 생성
    Material* sakurabridgeMaterial = CreateMaterial();

    sakurabridgeMaterial->SetLightingModel(LightingModel::Phong);
    sakurabridgeMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    // Diffuse Texture
    sakurabridgeMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraBridgeTexture",
            L"./data/Sakura/Sakura_Bridge.dds"
        )
    );

    // Normal Map
    sakurabridgeMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraBridgeNormal",
            L"./data/Sakura/Sakura_Bridge_Normal.dds"
        )
    );

    // GameObject 생성
    GameObject* sakurabridge =
        new GameObject("Sakura_Bridge");

    // Transform
    sakurabridge->transform.SetWorldPosition({
        -230.0f, 28.0f, 450.0f
        });

    sakurabridge->transform.SetLocalEulerAngles(
        { 90.0f, 0.0f, 0.0f }
    );

    sakurabridge->transform.SetWorldScale({
        150.0f, 150.0f, 150.0f
        });

    // Renderer
    sakurabridge->AddComponent<ModelRenderer>(
        sakurabridgeModel,
        sakurabridgeMaterial
    );

    // Collider
    MeshCollider* bridgeCollider =
        sakurabridge->AddComponent<MeshCollider>(sakurabridgeModel, 32);

    // 디버그 : 출력 창에서 삼각형 수 확인 (0이면 모델/getter 문제)
    {
        char msg[256];
        sprintf_s(msg,
            "[MeshCollider] Terrace %d, Stairs %d, Bridge %d triangles\n",
            terraceCollider->GetTriangleCount(),
            stairsCollider->GetTriangleCount(),
            bridgeCollider->GetTriangleCount());
        OutputDebugStringA(msg);
    }

    // Scene 등록
    AddGameObject(sakurabridge);

    // =====================================================
    // Sakura Pavilion (정자)
    // =====================================================

    ModelClass* sakurapavilionModel =
        resourceManager->GetModel("Sakura_Pavilion");

    if (!sakurapavilionModel)
    {
        return;
    }

    Material* sakurapavilionMaterial = CreateMaterial();

    sakurapavilionMaterial->SetLightingModel(LightingModel::Phong);
    sakurapavilionMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakurapavilionMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraPavilionTexture",
            L"./data/Sakura/Sakura_Pavilion.dds"
        )
    );

    sakurapavilionMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraPavilionNormal",
            L"./data/Sakura/Sakura_Pavilion_Normal.dds"
        )
    );

    GameObject* sakurapavilion =
        new GameObject("Sakura_Pavilion");

    sakurapavilion->transform.SetWorldPosition({
        -450.0f, 77.0f, 470.0f
        });

    sakurapavilion->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 90.0f
        });

    sakurapavilion->transform.SetWorldScale({
        200.0f, 200.0f, 200.0f
        });

    sakurapavilion->AddComponent<ModelRenderer>(
        sakurapavilionModel,
        sakurapavilionMaterial
    );

    // Collider
    sakurapavilion->AddComponent<MeshCollider>(sakurapavilionModel, 32);

    AddGameObject(sakurapavilion);


    // =====================================================
    // Sakura Shrine (신사)
    // =====================================================

    ModelClass* sakurashrineModel =
        resourceManager->GetModel("Sakura_Shrine");

    if (!sakurashrineModel)
    {
        return;
    }

    Material* sakurashrineMaterial = CreateMaterial();

    sakurashrineMaterial->SetLightingModel(LightingModel::Phong);
    sakurashrineMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakurashrineMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraShrineTexture",
            L"./data/Sakura/Sakura_Shrine.dds"
        )
    );

    sakurashrineMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraShrineNormal",
            L"./data/Sakura/Sakura_Shrine_Normal.dds"
        )
    );

    GameObject* sakurashrine =
        new GameObject("Sakura_Shrine");

    sakurashrine->transform.SetWorldPosition({
        0.0f, 79.3f, 480.0f
        });

    sakurashrine->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    sakurashrine->transform.SetWorldScale({
        200.0f, 200.0f, 200.0f
        });

    sakurashrine->AddComponent<ModelRenderer>(
        sakurashrineModel,
        sakurashrineMaterial
    );

    // Collider
    sakurashrine->AddComponent<MeshCollider>(sakurashrineModel, 32);

    AddGameObject(sakurashrine);

    // =====================================================
    // Sakura Stone Lantern (석등)
    // =====================================================

    ModelClass* sakurastonelanternModel =
        resourceManager->GetModel("Sakura_StoneLantern");

    if (!sakurastonelanternModel)
    {
        return;
    }

    Material* sakurastonelanternMaterial = CreateMaterial();

    sakurastonelanternMaterial->SetLightingModel(LightingModel::Phong);
    sakurastonelanternMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakurastonelanternMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraStoneLanternTexture",
            L"./data/Sakura/Sakura_StoneLantern.dds"
        )
    );

    sakurastonelanternMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraStoneLanternNormal",
            L"./data/Sakura/Sakura_StoneLantern_Normal.dds"
        )
    );

    GameObject* sakurastonelantern =
        new GameObject("Sakura_StoneLantern");

    sakurastonelantern->transform.SetWorldPosition({
        35.0f, -50.0f, 170.0f
        });

    sakurastonelantern->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    sakurastonelantern->transform.SetWorldScale({
        50.0f, 50.0f, 50.0f
        });

    sakurastonelantern->AddComponent<ModelRenderer>(
        sakurastonelanternModel,
        sakurastonelanternMaterial
    );

    // Collider
    sakurastonelantern->AddComponent<MeshCollider>(sakurastonelanternModel, 32);

    AddGameObject(sakurastonelantern);

    // Sakura_StoneLantern Point Light
    GameObject* sakurastonelanternLightObject =
        new GameObject("Sakura_StoneLantern_Light");

    sakurastonelanternLightObject->SetParent(sakurastonelantern);

    // 광원 위치 (World Position) - 실제 발광부에 맞춰 조절
    sakurastonelanternLightObject->transform.SetWorldPosition({
        35.0f, -30.0f, 170.0f
        });

    PointLight* sakurastonelanternLight =
        sakurastonelanternLightObject->AddComponent<PointLight>();

    sakurastonelanternLight->SetDiffuseColor({
        1.0f, 0.45f, 0.12f, 1.0f
        });

    sakurastonelanternLight->SetIntensity(8.6f);
    sakurastonelanternLight->SetRange(150.0f);
    sakurastonelanternLight->SetAttenuation({
        1.0f, 0.01f, 0.0001f
        });

    AddGameObject(sakurastonelanternLightObject);

    // =====================================================
    // Sakura Stone Lantern2 (석등2)
    // =====================================================

    ModelClass* sakurastonelantern2Model =
        resourceManager->GetModel("Sakura_StoneLantern");

    if (!sakurastonelantern2Model)
    {
        return;
    }

    Material* sakurastonelantern2Material = CreateMaterial();

    sakurastonelantern2Material->SetLightingModel(LightingModel::Phong);
    sakurastonelantern2Material->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakurastonelantern2Material->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraStoneLanternTexture",
            L"./data/Sakura/Sakura_StoneLantern.dds"
        )
    );

    sakurastonelantern2Material->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraStoneLanternNormal",
            L"./data/Sakura/Sakura_StoneLantern_Normal.dds"
        )
    );

    GameObject* sakurastonelantern2 =
        new GameObject("Sakura_StoneLantern2");

    sakurastonelantern2->transform.SetWorldPosition({
        -35.0f, -50.0f, 170.0f
        });

    sakurastonelantern2->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    sakurastonelantern2->transform.SetWorldScale({
        50.0f, 50.0f, 50.0f
        });

    sakurastonelantern2->AddComponent<ModelRenderer>(
        sakurastonelantern2Model,
        sakurastonelantern2Material
    );

    // Collider
    sakurastonelantern2->AddComponent<MeshCollider>(sakurastonelantern2Model, 32);

    AddGameObject(sakurastonelantern2);

    // Sakura_StoneLantern2 Point Light
    GameObject* sakurastonelantern2LightObject =
        new GameObject("Sakura_StoneLantern2_Light");

    sakurastonelantern2LightObject->SetParent(sakurastonelantern2);

    // 광원 위치 (World Position) - 실제 발광부에 맞춰 조절
    sakurastonelantern2LightObject->transform.SetWorldPosition({
        -35.0f, -30.0f, 170.0f
        });

    PointLight* sakurastonelantern2Light =
        sakurastonelantern2LightObject->AddComponent<PointLight>();

    sakurastonelantern2Light->SetDiffuseColor({
        1.0f, 0.45f, 0.12f, 1.0f
        });

    sakurastonelantern2Light->SetIntensity(8.6f);
    sakurastonelantern2Light->SetRange(150.0f);
    sakurastonelantern2Light->SetAttenuation({
        1.0f, 0.01f, 0.0001f
        });

    AddGameObject(sakurastonelantern2LightObject);

    // =====================================================
    // Sakura Tree (벚꽃나무)
    // =====================================================

    ModelClass* sakuratreeModel =
        resourceManager->GetModel("Sakura_Tree");

    if (!sakuratreeModel)
    {
        return;
    }

    Material* sakuratreeMaterial = CreateMaterial();

    sakuratreeMaterial->SetLightingModel(LightingModel::Phong);
    sakuratreeMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakuratreeMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraFbxTreeTexture",
            L"./data/Sakura/Sakura_Tree.dds"
        )
    );

    sakuratreeMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraTreeNormal",
            L"./data/Sakura/Sakura_Tree_Normal.dds"
        )
    );

    GameObject* sakuratree =
        new GameObject("Sakura_Tree");

    sakuratree->transform.SetWorldPosition({
        120.0f, 15.0f, 0.0f
        });

    sakuratree->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 90.0f
        });

    sakuratree->transform.SetWorldScale({
        300.0f, 300.0f, 300.0f
        });

    sakuratree->AddComponent<ModelRenderer>(
        sakuratreeModel,
        sakuratreeMaterial
    );

    // Collider
    sakuratree->AddComponent<MeshCollider>(sakuratreeModel, 32);

    AddGameObject(sakuratree);

    // =====================================================
    // Sakura Lantern (등불)
    // =====================================================

    ModelClass* sakuralanternModel =
        resourceManager->GetModel("Sakura_Lantern");

    if (!sakuralanternModel)
    {
        return;
    }

    Material* sakuralanternMaterial = CreateMaterial();

    sakuralanternMaterial->SetLightingModel(LightingModel::Phong);
    sakuralanternMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakuralanternMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraLanternTexture",
            L"./data/Sakura/Sakura_Lantern.dds"
        )
    );

    sakuralanternMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraLanternNormal",
            L"./data/Sakura/Sakura_Lantern_Normal.dds"
        )
    );

    GameObject* sakuralantern =
        new GameObject("Sakura_Lantern");

    sakuralantern->transform.SetWorldPosition({
        125.0f, -25.0f, 40.0f
        });

    sakuralantern->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    sakuralantern->transform.SetWorldScale({
        40.0f, 40.0f, 40.0f
        });

    sakuralantern->AddComponent<ModelRenderer>(
        sakuralanternModel,
        sakuralanternMaterial
    );

    // Collider
    sakuralantern->AddComponent<MeshCollider>(sakuralanternModel, 32);

    AddGameObject(sakuralantern);

    // Sakura_Lantern Point Light
    GameObject* sakuralanternLightObject =
        new GameObject("Sakura_Lantern_Light");

    sakuralanternLightObject->SetParent(sakuralantern);

    // 광원 위치 (World Position) - 실제 발광부에 맞춰 조절
    sakuralanternLightObject->transform.SetWorldPosition({
        125.0f, -40.0f, 40.0f
        });

    PointLight* sakuralanternLight =
        sakuralanternLightObject->AddComponent<PointLight>();

    sakuralanternLight->SetDiffuseColor({
        1.0f, 0.45f, 0.12f, 1.0f
        });

    sakuralanternLight->SetIntensity(8.6f);
    sakuralanternLight->SetRange(150.0f);
    sakuralanternLight->SetAttenuation({
        1.0f, 0.01f, 0.0001f
        });

    AddGameObject(sakuralanternLightObject);

    // =====================================================
    // Sakura Island (부유섬)
    // =====================================================

    ModelClass* sakuraislandModel =
        resourceManager->GetModel("Sakura_Island");

    if (!sakuraislandModel)
    {
        return;
    }

    Material* sakuraislandMaterial = CreateMaterial();

    sakuraislandMaterial->SetLightingModel(LightingModel::Phong);
    sakuraislandMaterial->SetSpecularColor({ 0.2f, 0.2f, 0.2f, 1.0f });

    sakuraislandMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraIslandTexture",
            L"./data/Sakura/Sakura_Island.dds"
        )
    );

    sakuraislandMaterial->SetNormalMap(
        resourceManager->LoadTexture(
            "SakuraIslandNormal",
            L"./data/Sakura/Sakura_Island_Normal.dds"
        )
    );

    GameObject* sakuraisland =
        new GameObject("Sakura_Island");

    sakuraisland->transform.SetWorldPosition({
        -300.0f, 0.0f, 800.0f
        });

    sakuraisland->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    sakuraisland->transform.SetWorldScale({
        400.0f, 400.0f, 400.0f
        });

    sakuraisland->AddComponent<ModelRenderer>(
        sakuraislandModel,
        sakuraislandMaterial
    );

    sakuraisland->AddComponent<Floater>(
        20.0f,
        0.5f,
        1.0f
    );

    AddGameObject(sakuraisland);

    // =====================================================
    // Sakura Island Point Light
    // =====================================================

    GameObject* sakuraislandLightObject =
        new GameObject("Sakura_Island_Light");

    // 부유섬의 자식으로 설정
    sakuraislandLightObject->SetParent(sakuraisland);

    // 광원 위치 (Local Position) - 부유섬의 중심에서 약간 위쪽으로 조절
    sakuraislandLightObject->transform.SetLocalPosition({
        0.0f, -0.23f, -0.2f
        });

    // Point Light 생성
    PointLight* sakuraislandLight =
        sakuraislandLightObject->AddComponent<PointLight>();

    // 푸른빛
    sakuraislandLight->SetDiffuseColor({
        0.2f, 0.5f, 1.0f, 1.0f
        });

    // 광원 강도
    sakuraislandLight->SetIntensity(5.0f);

    // 광원 범위
    sakuraislandLight->SetRange(300.0f);

    // 거리 감쇠
    sakuraislandLight->SetAttenuation({
        1.0f, 0.005f, 0.00005f
        });

    // Scene 등록
    AddGameObject(sakuraislandLightObject);

    // =====================================================
    // BGM (과제 3.3 : DirectSound 루프 재생)
    // =====================================================
    // 소리 전용 빈 GameObject에 AudioSource Component를 붙인다.
    // Scene이 바뀌면 GameObject와 함께 지워지면서 BGM도 자동으로 멈춤
    GameObject* bgmObject = new GameObject("BGM");

    AudioSource* bgm = bgmObject->AddComponent<AudioSource>(
        L"./data/Sakura/Sakura_BGM.wav"
    );

    bgm->SetLoop(true);          // 끝나면 처음부터 반복
    bgm->SetVolume(0.6f);        // 0.0 ~ 1.0
    bgm->SetPlayOnStart(true);   // 첫 Update에서 자동 재생

    AddGameObject(bgmObject);


}