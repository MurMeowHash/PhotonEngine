#pragma once

#include "Public/UniformBuffers/Scene.hlsl"

float3 SampleSkybox(float3 worldDirection) {
    return Scene_skyboxTexture.SampleLevel(Scene_skyboxTextureSampler, worldDirection, 0).rgb;
}
