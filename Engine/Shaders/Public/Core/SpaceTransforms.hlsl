#pragma once

#include "Public/Core/Common.hlsl"
#include "Public/UniformBuffers/Object.hlsl"

float3 TransformLocalToWorld(float3 localPosition) {
    return mul(Object.localToWorld, float4(localPosition, 1.0)).xyz;
}

float4 TransformLocalToClip(float3 localPosition) {
    return mul(View.worldToClip, mul(Object.localToWorld, float4(localPosition, 1.0)));
}

float3 TransformNDCToWorld(float2 ndcPosition, float depth) {
    float4 worldPositionHomogenous = mul(View.clipToWorld, float4(ndcPosition, depth, 1.0));
    return worldPositionHomogenous.xyz / worldPositionHomogenous.w;
}

float2 TransformTexCoordToNDC(float2 texCoord) {
    return texCoord * 2.0 - 1.0;
}

float2 TransformNDCToTexCoord(float2 uv) {
    return uv * 0.5 + 0.5;
}
