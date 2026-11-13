#include "Public/ScreenPass.hlsl"
#include "Public/Core/Common.hlsl"
#include "Public/Core/SpaceTransforms.hlsl"
#include "Public/SkyboxPass.hlsl"

float4 SkyboxPassFS(ScreenPassVSOutput input) : SV_Target0 {
    float2 ndc = TransformTexCoordToNDC(input.uv);
    float3 worldPosition = TransformNDCToWorld(ndc, 1.0);
    float3 worldDirection = normalize(worldPosition - View.worldCameraOrigin);
    return float4(SampleSkybox(worldDirection), 1.0);
}
