#pragma once

#include <DirectXMath.h>
#include <cstdint>
#include <vector>

struct Vertex
{
    DirectX::XMFLOAT3 position;
    DirectX::XMFLOAT3 normal;
    DirectX::XMFLOAT2 uv;
    DirectX::XMFLOAT3 color;
    float visibility = 1;
};

struct Scene
{
    bool triangle = false;
    bool showEdges = false;
    bool paused = false;
    uint32_t mode = 3;
    float time = 0;
    DirectX::XMFLOAT2 light = { -3.2f, 4.0f };
};

// Each row of the HLSL constant buffer occupies 16 bytes (Common.hlsli).
struct SceneConstants
{
    DirectX::XMFLOAT4X4 world;
    DirectX::XMFLOAT4X4 viewProjection;
    DirectX::XMFLOAT3 lightPosition;
    uint32_t mode;
    DirectX::XMFLOAT3 cameraPosition;
    uint32_t showEdges;
    float aspect;
    float padding[3];
};
static_assert(sizeof(SceneConstants) == 11 * 16);

constexpr uint32_t TextureSize = 512;
std::vector<Vertex> MakeVertices();
std::vector<uint32_t> MakeTexture();
SceneConstants MakeConstants(const Scene& scene, float aspect);
