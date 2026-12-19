#include "Common.hlsli"

struct Vertex
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float3 color : COLOR0;
    float visibility : TEXCOORD2;
};

PixelInput main(Vertex vertex, uint id : SV_VertexID)
{
    PixelInput output;
    float4 position = mul(float4(vertex.position, 1), world);
    output.position = mul(position, viewProjection);
    output.worldPosition = position.xyz;
    // The world matrix contains only rotation and translation.
    output.normal = mul(vertex.normal, (float3x3)world);
    output.uv = vertex.uv;
    output.color = vertex.color;
    output.visibility = vertex.visibility;

    // Each group of three vertices is an independent triangle.
    const float3 corners[3] = { float3(1, 0, 0), float3(0, 1, 0), float3(0, 0, 1) };
    output.barycentric = corners[id % 3];
    return output;
}
