#pragma once

#include "Public/Core/Common.hlsl"
#include "Public/UniformBuffers/Object.hlsl"

float3 TransformLocalToWorld(float3 localPosition) {
    return mul(Object.LocalToWorld, float4(localPosition, 1.0)).xyz;
}

float4 TransformLocalToClip(float3 localPosition) {
    return mul(View.WorldToClip, mul(Object.LocalToWorld, float4(localPosition, 1.0)));
}