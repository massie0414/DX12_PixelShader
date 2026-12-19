#include "Common.hlsli"

float4 main(float4 position : SV_POSITION, float2 uv : TEXCOORD0) : SV_TARGET
{
    float2 p = (uv - 0.5) * float2(aspect, 1.0);
    float2 offset = p + float2(0.2, 0.28);
    float glow = exp(-3.4 * dot(offset, offset));
    float3 color = lerp(float3(0.003, 0.005, 0.016), float3(0.022, 0.052, 0.096), glow);
    return float4(color, 1);
}
