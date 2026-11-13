#include "Public/Core/SpaceTransforms.hlsl"
#include "Public/UniformBuffers/Material.hlsl"

struct DummyTriangleVSInput {
    float3 Position : POSITION;
    float2 UV : TEXCOORD;
};

struct DummyTriangleVSOutput {
    float4 Position : SV_Position;
    float2 UV : TEXCOORD0;
};

DummyTriangleVSOutput DummyTriangleVS(DummyTriangleVSInput Input) {
    DummyTriangleVSOutput Output;
    Output.Position = TransformLocalToClip(Input.Position);
    Output.UV = Input.UV;
    return Output;
}

float4 DummyTriangleFS(DummyTriangleVSOutput Input) : SV_Target0 {
    return float4(Material_BaseColorTexture.Sample(Material_BaseColorSampler, Input.UV).rgb, 1.0);
}
