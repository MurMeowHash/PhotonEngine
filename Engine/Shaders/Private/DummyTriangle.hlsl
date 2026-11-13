#include "Public/Core/SpaceTransforms.hlsl"
#include "Public/UniformBuffers/Material.hlsl"

struct DummyTriangleVSInput {
    float3 position : POSITION;
    float2 uv : TEXCOORD;
};

struct DummyTriangleVSOutput {
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

DummyTriangleVSOutput DummyTriangleVS(DummyTriangleVSInput input) {
    DummyTriangleVSOutput output;
    output.position = TransformLocalToClip(input.position);
    output.uv = input.uv;
    return output;
}

float4 DummyTriangleFS(DummyTriangleVSOutput input) : SV_Target0 {
    return float4(Material_baseColorTexture.Sample(Material_baseColorSampler, input.uv).rgb, 1.0);
}
