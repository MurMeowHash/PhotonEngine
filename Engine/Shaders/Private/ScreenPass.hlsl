#include "Public/ScreenPass.hlsl"
#include "Public/Core/SpaceTransforms.hlsl"

ScreenPassVSOutput ScreenPassVS(uint vertexId : SV_VertexID) {
    ScreenPassVSOutput output;
    output.uv = GenerateFullScreenTriangleTexCoord(vertexId);
    output.svPosition = float4(TransformTexCoordToNDC(output.uv), 1.0, 1.0);
    return output;
}
