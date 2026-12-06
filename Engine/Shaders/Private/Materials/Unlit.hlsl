#include "Public/Core/SpaceTransforms.hlsl"

struct UnlitVSInput {
    float3 localPosition : POSITION;
    float2 uv : TEXCOORD;
};

struct UnlitVSOutput {
    float4 clipPosition : SV_Position;
    float2 uv : TEXCOORD0;
};

struct MaterialUniformData {
    float4 baseColor;
};

ConstantBuffer<MaterialUniformData> Material;
Texture2D<float4> Material_baseColorTexture;
SamplerState Material_baseColorTextureSampler;

UnlitVSOutput UnlitVS(UnlitVSInput input) {
    UnlitVSOutput output;
    output.clipPosition = TransformLocalToClip(input.localPosition);
    output.uv = input.uv;
    return output;
}

float4 UnlitFS(UnlitVSOutput input) : SV_Target0 {
    return float4(Material_baseColorTexture.Sample(Material_baseColorTextureSampler, input.uv).rgb * Material.baseColor.rgb, 1.0);
}
