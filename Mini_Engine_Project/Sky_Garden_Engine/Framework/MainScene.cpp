#include "MainScene.h"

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
#include "Material.h"
#include "DirectionalLight.h"
#include "PointLight.h"
#include "SpotLight.h"



MainScene::MainScene()
{
    m_MainCamera = nullptr;
    m_CutsceneCamera = nullptr;
}

MainScene::~MainScene()
{
}

void MainScene::Update(float deltaTime)
{
    // 기존 GameObject / Component들의 Update 실행
    Scene::Update(deltaTime);

    // 1번 키 : MainCamera
    if (GetAsyncKeyState('1') & 0x8000)
    {
        SetActiveCamera(m_MainCamera);
    }

    // 2번 키 : CutsceneCamera
    if (GetAsyncKeyState('2') & 0x8000)
    {
        SetActiveCamera(m_CutsceneCamera);
    }
}

void MainScene::Initialize(ResourceManager* resourceManager)
{
    // =====================================================
    // Main Camera
    // =====================================================
    GameObject* mainCamera = new GameObject("MainCamera");

    mainCamera->transform.SetWorldPosition({
        0.0f,
        -200.0f,
        -1600.0f
        });

    m_MainCamera =
        mainCamera->AddComponent<CameraComponent>();
    mainCamera->AddComponent<FreeCameraController>();

    SetActiveCamera(m_MainCamera);

    AddGameObject(mainCamera);

    // =====================================================
    // CutScene Camera
    // =====================================================
    GameObject* cutsceneCamera =
        new GameObject("CutsceneCamera");

    cutsceneCamera->transform.SetWorldPosition({
        500.0f,
        500.0f,
        500.0f
        });

    cutsceneCamera->transform.SetLocalEulerAngles({ 45.0f, -135.0f, 0.0f });

    m_CutsceneCamera =
        cutsceneCamera->AddComponent<CameraComponent>();
    cutsceneCamera->AddComponent<FreeCameraController>();

    AddGameObject(cutsceneCamera);

    // =====================================================
	// Ambient Color
    // =====================================================
    SetAmbientColor({
        0.1f, 0.1f, 0.1f, 1.0f
        });

    // =====================================================
    // DirectionalLight
    // =====================================================
    // Light의 Forward(+Z)를 아래쪽으로 기울여 태양광처럼 사용.
    GameObject* sunLightObject = new GameObject("TestDirectionalLight");
    sunLightObject->transform.SetLocalEulerAngles({
        45.0f, -30.0f, 0.0f
        });

    DirectionalLight* sunLight =
        sunLightObject->AddComponent<DirectionalLight>();
    sunLight->SetDiffuseColor({ 1.0f, 0.94f, 0.85f, 1.0f });
    sunLight->SetIntensity(0.3f);
    AddGameObject(sunLightObject);

    // =====================================================
    // SpotLight * 2
    // =====================================================
    GameObject* frontSpotObject = new GameObject("TestSpotLightFront");
    frontSpotObject->transform.SetWorldPosition({
        -150.0f, 750.0f, 0.0f
        });
    frontSpotObject->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    SpotLight* frontSpot =
        frontSpotObject->AddComponent<SpotLight>();
    frontSpot->SetDiffuseColor({ 0.35f, 0.85f, 1.0f, 1.0f });
    frontSpot->SetIntensity(4.0f);
    frontSpot->SetRange(20000.0f);
    frontSpot->SetAttenuation({ 1.0f, 0.0008f, 0.0000005f });
    frontSpot->SetInnerAngle(10.0f);
    frontSpot->SetOuterAngle(20.0f);
    AddGameObject(frontSpotObject);

    GameObject* backSpotObject = new GameObject("TestSpotLightBack");
    backSpotObject->transform.SetWorldPosition({
        150.0f, 750.0f, 0.0f
        });
    backSpotObject->transform.SetLocalEulerAngles({
        90.0f, 0.0f, 0.0f
        });

    SpotLight* backSpot =
        backSpotObject->AddComponent<SpotLight>();
    backSpot->SetDiffuseColor({ 1.0f, 0.55f, 0.85f, 1.0f });
    backSpot->SetIntensity(4.0f);
    backSpot->SetRange(20000.0f);
    backSpot->SetAttenuation({ 1.0f, 0.0008f, 0.0000005f });
    backSpot->SetInnerAngle(10.0f);
    backSpot->SetOuterAngle(20.0f);
    AddGameObject(backSpotObject);

    // =====================================================
    // PointLights * 4
    // =====================================================

    const int pointLightCount = 4;

    const char* pointLightNames[pointLightCount] =
    {
        "PointLight_Red",
        "PointLight_Blue",
        "PointLight_Yellow",
        "PointLight_White"
    };

    DirectX::XMFLOAT3 pointLightPositions[pointLightCount] =
    {
        { -350.0f, -350.0f,  350.0f },
        {  350.0f, -350.0f,  350.0f },
        { -350.0f, -350.0f, -350.0f },
        {  350.0f, -350.0f, -350.0f }
    };

    DirectX::XMFLOAT4 pointLightColors[pointLightCount] =
    {
        { 1.0f, 0.0f, 0.0f, 1.0f }, // Red
        { 0.0f, 0.0f, 1.0f, 1.0f }, // Blue
        { 1.0f, 1.0f, 0.0f, 1.0f }, // Yellow
        { 1.0f, 1.0f, 1.0f, 1.0f }  // White
    };

    for (int i = 0; i < pointLightCount; i++)
    {
        GameObject* lightObject =
            new GameObject(pointLightNames[i]);

        // 독립적인 Transform
        lightObject->transform.SetWorldPosition(
            pointLightPositions[i]
        );

        // 독립적인 PointLight Component
        PointLight* light =
            lightObject->AddComponent<PointLight>();

        light->SetDiffuseColor(pointLightColors[i]);
        light->SetIntensity(12.0f);
        light->SetRange(270.0f);

        light->SetAttenuation({
            1.0f,
            0.003f,
            0.00002f
            });

        // Scene 및 LightManager에 자동 등록
        AddGameObject(lightObject);
    }


    // =====================================================
    // SkyBox
    // =====================================================

    GameObject* sky =
        new GameObject("skymap");

    SkyBoxRenderer* skyRenderer =
        sky->AddComponent<SkyBoxRenderer>(
            resourceManager->GetCubeMap("skymap")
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


    // Scene에 등록
    AddGameObject(sky);


    // =====================================================
    // Magic Billboard
    // =====================================================

    ModelClass* magicBillboardModel =
        resourceManager->GetModel("MagicBillboard");

    GameObject* magicBillboard =
        new GameObject("MagicBillboard");

    Material* billboardMaterial = CreateMaterial();

    billboardMaterial->SetLightingModel(LightingModel::Phong);

    billboardMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "MagicBillboardTexture",
            L"./data/Magic_Billboard.dds"
        )
    );

    magicBillboard->AddComponent<BillboardRenderer>(
        magicBillboardModel,
        billboardMaterial
    );

    magicBillboard->transform.SetWorldPosition({
        0.0f,
        200.0f,
        0.0f
        });

    magicBillboard->transform.SetWorldScale({
        75.0f,
        75.0f,
        75.0f
        });




    AddGameObject(magicBillboard);


    // =====================================================
    // Guardian Lion
    // =====================================================

    ModelClass* guardianLionModel =
        resourceManager->GetModel("GuardianLion");

    if (!guardianLionModel)
    {
        return;
    }

    // GuardianLion Material: 모델과 독립적으로 Texture 선택
    Material* guardianLionMaterial = CreateMaterial();
    guardianLionMaterial->SetLightingModel(LightingModel::Phong);
    guardianLionMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "GuardianLionTexture",
            L"./data/Guardian_Lion.dds"
        )
    );

    // GameObject 생성
    GameObject* guardianLion =
        new GameObject("GuardianLion");

    // 위치 / 크기 설정
    guardianLion->transform.SetWorldScale({
        80.0f,
        80.0f,
        80.0f
        });


    guardianLion->transform.SetWorldPosition({
        0.0f,
        0.0f,
        60.0f
        });

    //guardianLion->AddComponent<Rotator>(1.0f);
    guardianLion->AddComponent<ModelRenderer>(
        guardianLionModel, guardianLionMaterial
    );


    // Scene에 등록
    AddGameObject(guardianLion);

    // =====================================================
    // Sakura Tree
    // =====================================================

    ModelClass* sakuraTreeModel =
        resourceManager->GetModel("SakuraTree");


    if (!sakuraTreeModel)
    {
        return;
    }

    // SakuraTree Material: 모델과 독립적으로 Texture 선택
    Material* sakuraTreeMaterial = CreateMaterial();
    sakuraTreeMaterial->SetLightingModel(LightingModel::Phong);
    sakuraTreeMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "SakuraTreeTexture",
            L"./data/Sakura_Tree.dds"
        )
    );

    GameObject* sakuraTree =
        new GameObject("SakuraTree");

    // Transform 설정
    sakuraTree->transform.SetWorldScale({
        150.0f,
        150.0f,
        150.0f
        });


    sakuraTree->transform.SetWorldPosition({
        -160.0f,
        50.0f,
        180.0f
        });


    sakuraTree->AddComponent<ModelRenderer>(
        sakuraTreeModel, sakuraTreeMaterial
    );

    AddGameObject(sakuraTree);


    // =====================================================
    // Floating Alter
    // =====================================================

    ModelClass* floatingAlterModel =
        resourceManager->GetModel("FloatingAlter");

    if (!floatingAlterModel)
    {
        return;
    }
    // FloatingAlter Material: 모델과 독립적으로 Texture 선택
    Material* floatingAlterMaterial = CreateMaterial();
    floatingAlterMaterial->SetLightingModel(LightingModel::Phong);
    floatingAlterMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "FloatingAlterTexture",
            L"./data/Floating_Alter.dds"
        )
    );

    GameObject* floatingAlter =
        new GameObject("FloatingAlter");

    floatingAlter->transform.SetWorldScale({
        320.0f,
        120.0f,
        320.0f
        });

    floatingAlter->transform.SetWorldPosition({
        0.0f,
        -80.0f,
        0.0f
        });

    floatingAlter->AddComponent<ModelRenderer>(
        floatingAlterModel, floatingAlterMaterial
    );

    AddGameObject(floatingAlter);

    // =====================================================
    // Golden Spire
    // =====================================================
    ModelClass* goldenSpireModel =
        resourceManager->GetModel("GoldenSpire");

    if (!goldenSpireModel)
    {
        return;
    }

    // GoldenSpire Material: 모델과 독립적으로 Texture 선택
    Material* goldenSpireMaterial = CreateMaterial();
    goldenSpireMaterial->SetLightingModel(LightingModel::Phong);
    goldenSpireMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "GoldenSpireTexture",
            L"./data/Golden_Spire.dds"
        )
    );

    GameObject* goldenSpire =
        new GameObject("GoldenSpire");

    goldenSpire->transform.SetWorldScale({
        100.0f,
        100.0f,
        100.0f
        });


    goldenSpire->transform.SetWorldPosition({
        0.0f,
        -300.0f,
        0.0f
        });

    goldenSpire->AddComponent<ModelRenderer>(
        goldenSpireModel, goldenSpireMaterial
    );

    AddGameObject(goldenSpire);

    // =====================================================
    // CircleStone Root
    // =====================================================

    GameObject* circleStoneRoot =
        new GameObject("CircleStoneRoot");

    circleStoneRoot->transform.SetWorldPosition({
        0.0f,
        0.0f,
        0.0f
        });
    circleStoneRoot->transform.SetWorldScale({
        1.0f,
        1.0f,
        1.0f
        });

    circleStoneRoot->AddComponent<InputController>(300.0f);

    AddGameObject(circleStoneRoot);

    // =====================================================
    // CircleStone
    // =====================================================
    ModelClass* circleStoneModel =
        resourceManager->GetModel("CircleStone");

    ModelClass* crystalPrismModel =
        resourceManager->GetModel("CrystalPrism");

    if (!circleStoneModel || !crystalPrismModel)
    {
        MessageBoxW(
            nullptr,
            L"CircleStone 또는 CrystalPrism 로드 실패",
            L"MainScene",
            MB_OK
        );

        return;
    }

    Material* circleStoneMaterial = CreateMaterial();
    circleStoneMaterial->SetLightingModel(LightingModel::Phong);

    circleStoneMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "CircleStoneTexture",
            L"./data/Circle_Stone.dds"
        )
    );

    GameObject* circleStone =
        new GameObject("CircleStone");



    // 기존 위치와 크기
    circleStone->transform.SetWorldPosition({
        0.0f, -500.0f, 0.0f
        });

    circleStone->transform.SetWorldScale({
        1000.0f, 120.0f, 1000.0f
        });


    circleStone->AddComponent<ModelRenderer>(circleStoneModel, circleStoneMaterial);

    // 부모가 움직이면 아래의 수정들도 함께 움직인다.
    circleStone->AddComponent<Floater>(
        20.0f,
        0.5f,
        1.0f
    );

    circleStone->SetParent(circleStoneRoot);

    AddGameObject(circleStone);

    // =====================================================
    // Crystal Prism 중심 (빈 GameObject)
    // =====================================================
    // 공전 중심
    GameObject* orbitCenter =
        new GameObject("CrystalOrbitCenter");

    // CircleStone을 따라 이동
    orbitCenter->SetParent(circleStone);

    orbitCenter->transform.SetWorldPosition({
        0.0f, -300.0f, 0.0f
        });

    AddGameObject(orbitCenter);


    // =====================================================
    // Crystal Prism
    // =====================================================
    const int crystalCount = 12;
    const float orbitRadius = 700.0f;

    // ResourceManager에서 Texture 로드
    ID3D11ShaderResourceView* texture1 =
        resourceManager->LoadTexture(
            "CrystalTexture1",
            L"./data/Crystal_Prism.dds"
        );

    ID3D11ShaderResourceView* texture2 =
        resourceManager->LoadTexture(
            "CrystalTexture2",
            L"./data/Crystal_Prism2.dds"
        );

    Material* material1 = CreateMaterial();
    material1->SetLightingModel(LightingModel::Phong);
    material1->SetDiffuseTexture(texture1);
    material1->SetSpecularPower(8.0f);
    material1->SetEmissiveColor({
    1.0f, 0.2f, 1.0f, 1.0f
        });

    material1->SetEmissiveIntensity(0.8f);

    Material* material2 = CreateMaterial();
    material2->SetLightingModel(LightingModel::Phong);
    material2->SetDiffuseTexture(texture2);


    for (int i = 0; i < crystalCount; i++)
    {
        GameObject* crystal = new GameObject(
            "CrystalPrism_" + std::to_string(i + 1)
        );



        float startAngle =
            (XM_2PI / crystalCount) * i;

        crystal->SetParent(orbitCenter);

        // MainScene은 초기 위치만 설정
        crystal->transform.SetWorldPosition({
            std::cos(startAngle) * orbitRadius,
            -300.0f,
            std::sin(startAngle) * orbitRadius
            });

        crystal->transform.SetWorldScale({
            50.0f, 50.0f, 50.0f
            });

        crystal->AddComponent<ModelRenderer>(
            crystalPrismModel,
            (i % 2 == 0) ? material1 : material2
        );

        // 공전은 Orbiter가 전부 관리
        crystal->AddComponent<Orbiter>(
            &orbitCenter->transform,
            orbitRadius,
            0.3f,
            startAngle

        );
        // Crystal에 파란색 PointLight 추가
        PointLight* crystalLight =
            crystal->AddComponent<PointLight>();

        crystalLight->SetDiffuseColor({
            1.0f, 0.2f, 1.0f, 1.0f
            });

        crystalLight->SetIntensity(15.0f);
        crystalLight->SetRange(250.0f);

        crystalLight->SetAttenuation({
            1.0f,
            0.003f,
            0.00002f
            });

        AddGameObject(crystal);
    }






    // =====================================================
    // Crystal Prism2
    // =====================================================
    //
    // 4개의 CrystalPrism2 GameObject 생성
    // 각 오브젝트는 서로 다른 위치에서 상하 이동 + 자전
    // =====================================================
    ModelClass* crystalPrism2Model =
        resourceManager->GetModel("CrystalPrism2");

    if (!crystalPrism2Model)
    {
        return;
    }
    // 4개의 CrystalPrism2가 하나의 Material 공유
    Material* crystalPrism2Material = CreateMaterial();
    crystalPrism2Material->SetLightingModel(LightingModel::Phong);
    crystalPrism2Material->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "CrystalPrism2Texture",
            L"./data/Crystal_Prism2.dds"
        )
    );

    const int crystal2Count = 4;

    // 각 CrystalPrism2의 기본 위치
    DirectX::XMFLOAT3 crystal2Positions[crystal2Count] =
    {
        DirectX::XMFLOAT3(-400.0f, 120.0f,  400.0f),
        DirectX::XMFLOAT3(400.0f, 120.0f,  400.0f),
        DirectX::XMFLOAT3(-400.0f, 120.0f, -400.0f),
        DirectX::XMFLOAT3(400.0f, 120.0f, -400.0f)
    };


    for (int i = 0; i < crystal2Count; i++)
    {

        GameObject* crystal2 =
            new GameObject("CrystalPrism2");


        // 크기 설정
        crystal2->transform.SetWorldScale({
            50.0f,
            50.0f,
            50.0f
            });



        // 각 CrystalPrism2의 기본 위치 설정
        crystal2->transform.SetWorldPosition({
            crystal2Positions[i].x,
            crystal2Positions[i].y,
            crystal2Positions[i].z
            });


        // 4개의 GameObject가 하나의 CrystalPrism2 ModelClass를 공유
        crystal2->AddComponent<ModelRenderer>(
            crystalPrism2Model,
            crystalPrism2Material
        );



        // 각 오브젝트의 상하 움직임 시작 타이밍을 다르게 설정
        float startPhase =
            i * 2.0f;

        crystal2->AddComponent<Floater>(
            10.0f,
            0.5f,
            startPhase
        );


        // Y축 자전
        crystal2->AddComponent<Rotator>(0.5f);



        AddGameObject(crystal2);
    }

    // =====================================================
    // Lantern
    // =====================================================
    //
    // 4개의 Lantern GameObject 생성
    // 각 Lantern은 상하 이동 + Y축 자전
    // =====================================================

    ModelClass* lanternModel =
        resourceManager->GetModel("Lantern");

    if (!lanternModel)
    {
        return;
    }

    // 4개의 Lantern이 하나의 Material 공유
    Material* lanternMaterial = CreateMaterial();
    lanternMaterial->SetLightingModel(LightingModel::Phong);
    lanternMaterial->SetDiffuseTexture(
        resourceManager->LoadTexture(
            "LanternTexture",
            L"./data/Lantern.dds"
        )
    );

    const int lanternCount = 4;

    // Lighting Test: 랜턴마다 서로 다른 PointLight 색상 지정
    const DirectX::XMFLOAT4 lanternLightColors[lanternCount] =
    {
        { 1.0f, 0.55f, 0.22f, 1.0f }, // 따뜻한 주황
        { 1.0f, 0.36f, 0.54f, 1.0f }, // 분홍
        { 0.35f, 0.65f, 1.0f, 1.0f }, // 파랑
        { 0.75f, 0.42f, 1.0f, 1.0f } // 보라
    };

    DirectX::XMFLOAT3 lanternPositions[lanternCount] =
    {
        DirectX::XMFLOAT3(-150.0f, -300.0f,  150.0f),
        DirectX::XMFLOAT3(150.0f, -300.0f,  150.0f),
        DirectX::XMFLOAT3(-150.0f, -300.0f, -150.0f),
        DirectX::XMFLOAT3(150.0f, -300.0f, -150.0f)
    };


    for (int i = 0; i < lanternCount; i++)
    {
        // GameObject 생성
        GameObject* lantern =
            new GameObject("Lantern");


        // Transform 설정
        lantern->transform.SetWorldScale({
            50.0f,
            50.0f,
            50.0f
            });


        lantern->transform.SetWorldPosition({
            lanternPositions[i].x,
            lanternPositions[i].y,
            lanternPositions[i].z
            });


        // 모델 렌더링 Component
        lantern->AddComponent<ModelRenderer>(
            lanternModel,
            lanternMaterial
        );


        // 각 Lantern의 움직임 시작 시점을 다르게 설정
        float startPhase =
            i * 2.0f;


        // 상하 이동 Component
        lantern->AddComponent<Floater>(
            10.0f,
            0.5f,
            startPhase
        );


        // Y축 자전 Component
        lantern->AddComponent<Rotator>(0.5f);

        
        // Scene 등록 (Renderer와 Light가 함께 자동 등록됨)
        AddGameObject(lantern);
    }

    

}