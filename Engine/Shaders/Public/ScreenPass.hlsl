#pragma once

#include "Public/Core/SpaceTransforms.hlsl"

struct ScreenPassVSOutput {
    float4 svPosition : SV_Position;
    float2 uv : TEXCOORD0;
};

float2 GenerateFullScreenTriangleTexCoord(uint vertexId) {
    return float2((vertexId << 1) & 2, vertexId & 2);
}

float4 GenerateFullScreenTriangleVertexPosition(uint vertexId) {
    float2 texCoord = GenerateFullScreenTriangleTexCoord(vertexId);
    return float4(TransformTexCoordToNDC(texCoord), 1.0, 1.0);
}
