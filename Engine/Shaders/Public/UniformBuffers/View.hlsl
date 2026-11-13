#pragma once

struct ViewUniformData {
    float4x4 worldToView;
    float4x4 viewToClip;
    float4x4 worldToClip;
    float4x4 clipToWorld;
    float3 worldCameraOrigin;
    float time;
};

ConstantBuffer<ViewUniformData> View;

SamplerState View_sharedBilinearClampedSampler;