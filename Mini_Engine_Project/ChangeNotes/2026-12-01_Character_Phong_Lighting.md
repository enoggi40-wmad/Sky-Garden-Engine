# 캐릭터(Skinned Mesh)에 Phong 조명 적용 (2026-12-01)

## 목표
애니메이션 캐릭터도 씬의 Directional / Point / Spot 라이트를 받도록 한다.
뼈 변형은 Skinned 셰이더가 하고, 빛 계산은 Phong에서 쓰는 `LightingCommon.hlsli`를 그대로 재사용한다.

## 상수 버퍼 슬롯
| 슬롯 | 내용 | 비고 |
|---|---|---|
| VS b0 | World / View / Projection | 기존 |
| VS b1 | 뼈 행렬 128개 | 기존 |
| VS b2 | 카메라 위치 | **추가** (Phong은 VS b1이지만 뼈와 겹쳐서 b2) |
| PS b0 | 머티리얼 조명 (ambient / specular / emissive) | **추가**, LightingCommon.hlsli |
| PS b1 | 씬 광원 (LightData) | **추가**, LightingCommon.hlsli |

VS와 PS는 슬롯 번호를 따로 쓰므로 PS b0/b1은 뼈 버퍼(VS b1)와 충돌하지 않는다.

## 바뀐 파일
### data/skinnedShader.hlsl
- `#include "LightingCommon.hlsli"`
- VS b2 `CameraBuffer` 추가
- 스키닝을 "뼈마다 위치/노멀을 변환한 뒤 가중치로 섞기" 방식(v3)으로 변경
- VS 출력에 `worldPosition`, `viewDirection` 추가
- PS: `CalculateLighting()` + `ComposeLitColor()` (Phong PS와 같은 계산, 알파/노멀/라이트맵은 제외)

### SkinnedShaderClass.h / .cpp
- 버퍼 3개 추가: `m_CameraBuffer`(VS b2), `m_LightBuffer`(PS b0), `m_LightDataBuffer`(PS b1)
- 구조체 `CameraBufferType`, `LightBufferType`은 PhongShaderClass와 같은 형식
- `Render()`에 인자 추가: cameraPosition, ambientColor, specularColor, specularPower, emissiveColor, emissiveIntensity, lightData
- `D3DCompileFromFile`에 `D3D_COMPILE_STANDARD_FILE_INCLUDE` 지정 (hlsli include용)
- Shutdown에서 새 버퍼 해제

### SkinnedModelRenderer.cpp
- ModelRenderer의 Phong 경로와 같은 값(context.cameraPosition, context.lightData, context.ambientColor, 머티리얼 specular/emissive)을 셰이더로 전달
- `LightingModel::Unlit`이면 광원 0개 + ambient 1 + specular 0 → 예전처럼 텍스처 색 그대로

### SakuraScene.cpp
- `characterMaterial->SetLightingModel(LightingModel::Phong);` 한 줄 추가

## 참고
- Material 기본 specular는 흰색 / power 32라서 캐릭터가 번들거리면 `SetSpecularColor({0.2f,0.2f,0.2f,1})` 정도로 낮추면 된다.
- 원본 백업: /mnt/project-files/coursework/pa03/skinned_phong_v1/backup
