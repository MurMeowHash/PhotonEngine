#pragma once

#include "Public/UniformBuffers/Environment.hlsl"
#include "Public/UniformBuffers/View.hlsl"

float3 SampleSkybox(float3 worldDirection) {
    return Environment_skyboxTexture.SampleLevel(View_sharedBilinearClampedSampler, worldDirection, 0).rgb;
}
