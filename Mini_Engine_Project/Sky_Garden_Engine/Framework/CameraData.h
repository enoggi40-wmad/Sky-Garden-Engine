#pragma once

#include <DirectXMath.h>

// =====================================================
// CameraData
// 렌더러에 넘기는 "카메라가 보는 정보" 묶음
// 카메라가 GameObject(CameraComponent)든 에디터 카메라든
// 렌더러는 이것만 보고 그린다
// =====================================================
struct CameraData
{
    DirectX::XMMATRIX viewMatrix;
    DirectX::XMMATRIX projectionMatrix;
    DirectX::XMFLOAT3 position;
    DirectX::XMFLOAT3 forward;
};