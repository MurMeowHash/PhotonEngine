#include "Public/Core/SpaceTransforms.hlsl"

struct DummyTriangleVSInput {
    float3 Position : POSITION;
    float3 Color : COLOR;
};

struct DummyTriangleVSOutput {
    float4 Position : SV_Position;
    float3 Color : TEXCOORD0;
};

DummyTriangleVSOutput DummyTriangleVS(DummyTriangleVSInput Input) {
    DummyTriangleVSOutput Output;
    Output.Position = TransformLocalToClip(Input.Position);
    Output.Color = Input.Color;
    return Output;
}

float4 DummyTriangleFS(DummyTriangleVSOutput Input) : SV_Target0 {
    return float4((sin(View.Time) * 0.5 + 0.5) * Input.Color, 1.0);
}
