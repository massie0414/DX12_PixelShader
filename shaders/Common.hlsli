// Matches SceneConstants in Scene.h. DirectXMath uses row vectors.
cbuffer Scene : register(b0)
{
    row_major float4x4 world;
    row_major float4x4 viewProjection;
    float3 lightPosition;
    uint mode;
    float3 cameraPosition;
    uint showEdges;
    float aspect;
};

struct PixelInput
{
    float4 position : SV_POSITION;
    float3 worldPosition : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float3 color : COLOR0;
    float visibility : TEXCOORD2;
    noperspective float3 barycentric : TEXCOORD1;
};
