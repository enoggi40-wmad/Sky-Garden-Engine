# ShaderType → LightingModel 이름 변경 (2026-12-01)

## 왜 바꿨나
- 이 enum은 "어떤 셰이더 클래스를 쓰나"가 아니라 **조명을 계산하나 안 하나**를 고르는 값이다.
- 스킨 메시인지 아닌지는 Renderer 종류(ModelRenderer / SkinnedModelRenderer)가 정하고, 조명 방식은 이 값이 정한다.
- 그래서 이름을 `LightingModel`로, 조명 없는 `Texture`를 `Unlit`으로 바꿨다. **동작은 그대로**다.

## 바뀐 이름
| 이전 | 이후 |
|---|---|
| `ShaderType` | `LightingModel` |
| `ShaderType::Texture` | `LightingModel::Unlit` |
| `ShaderType::Phong` | `LightingModel::Phong` |
| `SetShaderType()` / `GetShaderType()` | `SetLightingModel()` / `GetLightingModel()` |
| `m_ShaderType` | `m_LightingModel` |
| `ShaderType.h` | `LightingModel.h` |

## 바뀐 파일
| 파일 | 수정 줄 수 |
|---|---|
| LightingModel.h (새 파일) | enum |
| Material.h | 4 |
| Material.cpp | 5 |
| ModelRenderer.h | 4 |
| ModelRenderer.cpp | 10 (지역변수 `shaderType` → `lightingModel` 포함) |
| SakuraScene.cpp | 13 |
| MainScene.cpp | 10 |
| Framework.vcxproj | 1 (`ClInclude ShaderType.h` → `LightingModel.h`) |
| Framework.vcxproj.filters | 1 |

## 안 바꾼 것
- `Framework.vcxproj` 284~287줄 `<ShaderType>Pixel</ShaderType>`: VS의 HLSL 컴파일 설정 태그라 그대로 둠.
- 다른 소스 파일, 인코딩(CP949), 줄바꿈은 그대로.

## 남은 것
- 기존 `ShaderType.h` 파일은 디스크에 남아 있음. 프로젝트에서는 빠졌고 아무도 include 안 하므로 직접 삭제하면 됨.

## 사용 예
```cpp
material->SetLightingModel(LightingModel::Phong);
```
