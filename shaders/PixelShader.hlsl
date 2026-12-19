#include "Common.hlsli"

Texture2D<float4> surface : register(t0);
SamplerState linearWrap : register(s0);

float3 shade(PixelInput input, float3 albedo)
{
    // Interpolating unit normals changes their length. Normalize per pixel.
    float3 N = normalize(input.normal);
    float3 L = normalize(lightPosition - input.worldPosition);
    float3 V = normalize(cameraPosition - input.worldPosition);
    float3 H = normalize(L + V);

    float diffuse = saturate(dot(N, L));
    float highlight = pow(saturate(dot(N, H)), 64.0) * diffuse;
    float rim = pow(1.0 - saturate(dot(N, V)), 3.0);
    float3 ambient = float3(0.12, 0.16, 0.24) * (1.0 + 0.4 * N.y);
    float3 lit = albedo * (ambient + 0.95 * diffuse)
               + 0.6 * highlight + float3(0.16, 0.37, 0.60) * rim;
    return lit * input.visibility;
}

float4 main(PixelInput input) : SV_TARGET
{
    // The rasterizer interpolates the three vertices' attributes at this pixel.
    float3 color = input.color;                            // 1. Vertex colors
    if (mode >= 2)
    {
        color = surface.Sample(linearWrap, input.uv).rgb; // 2. Texture
        if (mode == 3)
            color = shade(input, color);                  // 3. Texture + lighting
    }

    if (showEdges)
    {
        // A barycentric coordinate reaches zero on its opposite edge.
        float3 b = input.barycentric;
        float3 inside = smoothstep(0.0, 0.85 * fwidth(b), b);
        color = lerp(float3(0.005, 0.012, 0.028), color, min(inside.x, min(inside.y, inside.z)));
    }
    return float4(color, 1.0); // The sRGB render target encodes linear RGB.
}
