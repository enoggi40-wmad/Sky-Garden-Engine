#pragma once

// =====================================================
// RenderSettings
// 실행 중에 켜고 끄는 렌더링 옵션 (F5 ~ F8)
// 어디서든 RenderSettings::useAmbient 처럼 읽고 쓴다
// =====================================================

struct RenderSettings
{
    inline static bool useAmbient = true;   // F5
    inline static bool useDiffuse = true;   // F6
    inline static bool useSpecular = true;   // F7
    inline static bool useNormalMap = true;   // F8
};