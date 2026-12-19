// One oversized triangle covers the viewport without a vertex buffer.
float4 main(uint id : SV_VertexID, out float2 uv : TEXCOORD0) : SV_POSITION
{
    uv = float2((id << 1) & 2, id & 2);
    return float4(uv * float2(2, -2) + float2(-1, 1), 0, 1);
}
