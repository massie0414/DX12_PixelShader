#include "Scene.h"

#include <algorithm>
#include <array>
#include <cmath>

using namespace DirectX;

namespace
{
    // A trefoil curve swept by a circle. The tangent never points along the Z axis.
    constexpr int Rings = 180;
    constexpr int Sides = 32;
    constexpr float Radius = 0.46f;
    using Ring = std::array<Vertex, Sides + 1>;
    using Curve = std::array<XMVECTOR, Rings>;

    Curve MakeCurve()
    {
        Curve centers;
        for (int i = 0; i < Rings; ++i)
        {
            const float t = XM_2PI * i / Rings;
            centers[i] = XMVectorSet(0.74f * (sinf(t) + 2 * sinf(2 * t)),
                0.74f * (2 * cosf(2 * t) - cosf(t)), -0.88f * sinf(3 * t), 0);
        }
        return centers;
    }

    // Approximate occlusion once on the CPU. Nearby segments facing a vertex
    // block more light. This value is interpolated just like the vertex color.
    float Visibility(const Curve& centers, FXMVECTOR position, FXMVECTOR normal)
    {
        float blocked = 0;
        for (const auto& center : centers)
        {
            const XMVECTOR delta = center - position;
            const float facing = XMVectorGetX(XMVector3Dot(normal, delta));
            if (facing <= 0)
                continue;
            const float distance = XMVectorGetX(XMVector3Length(delta));
            const float proximity = std::max(0.f, 1.f - (distance - Radius) / 1.25f);
            blocked = std::max(blocked, proximity * facing / distance);
        }
        return 1 - 0.88f * blocked;
    }

    Ring MakeRing(const Curve& centers, int i)
    {
        const float u = static_cast<float>(i) / Rings;
        const XMVECTOR center = centers[i % Rings];
        const XMVECTOR tangent = XMVector3Normalize(
            centers[(i + 1) % Rings] - centers[(i + Rings - 1) % Rings]);
        const XMVECTOR axisX = XMVector3Normalize(XMVector3Cross(tangent, g_XMIdentityR2));
        const XMVECTOR axisY = XMVector3Cross(tangent, axisX);

        Ring ring;
        for (int j = 0; j <= Sides; ++j)
        {
            const float v = static_cast<float>(j) / Sides;
            const float angle = j == Sides ? 0 : XM_2PI * v;
            const XMVECTOR normal = cosf(angle) * axisX + sinf(angle) * axisY;
            const XMVECTOR position = center + Radius * normal;
            Vertex& vertex = ring[j];
            XMStoreFloat3(&vertex.position, position);
            XMStoreFloat3(&vertex.normal, normal);
            vertex.uv = { 3 * u, v };
            XMStoreFloat3(&vertex.color, 0.5f * (normal + g_XMOne));
            vertex.visibility = Visibility(centers, position, normal);
        }
        return ring;
    }

    // sRGB color stops for a seamless ribbon pattern.
    struct Stop { float at; XMFLOAT3 rgb; };
    constexpr Stop Palette[] = {
        { 0.00f, {  9,  30,  65 } }, { 0.08f, { 13,  51,  92 } },
        { 0.09f, {  9, 170, 188 } }, { 0.34f, { 79, 233, 207 } },
        { 0.35f, {248, 246, 219 } }, { 0.39f, {255, 249, 223 } },
        { 0.40f, { 13,  48,  81 } }, { 0.47f, { 22,  61, 102 } },
        { 0.48f, {255, 174,  61 } }, { 0.66f, {255,  87,  49 } },
        { 0.67f, {255, 225, 162 } }, { 0.69f, {255, 246, 207 } },
        { 0.70f, { 25,  80, 122 } }, { 0.87f, { 12,  48,  82 } },
        { 0.88f, { 49, 208, 208 } }, { 0.90f, { 49, 208, 208 } },
        { 0.91f, {  8,  27,  60 } }, { 1.00f, {  9,  30,  65 } }
    };

    uint32_t SamplePalette(float value)
    {
        const Stop* right = Palette + 1;
        while (value > right->at)
            ++right;
        const Stop& left = right[-1];
        const float weight = (value - left.at) / (right->at - left.at);
        auto channel = [weight](float a, float b) { return uint32_t(std::lerp(a, b, weight) + 0.5f); };
        return channel(left.rgb.x, right->rgb.x)
            | (channel(left.rgb.y, right->rgb.y) << 8)
            | (channel(left.rgb.z, right->rgb.z) << 16) | 0xff000000u;
    }
}

std::vector<Vertex> MakeVertices()
{
    // The first draw range is one triangle. Vary the normals to show per-pixel lighting.
    std::vector<Vertex> vertices = {
        { { 0.0f,  2.35f, 0 }, { 0.0f,  0.8f, -0.6f }, { 0.5f, 0 }, { 1, 0, 0 } },
        { { 2.58f, -2.1f, 0 }, { 0.7f, -0.5f, -0.5f }, { 1,    1 }, { 0, 1, 0 } },
        { {-2.58f, -2.1f, 0 }, {-0.7f, -0.5f, -0.5f }, { 0,    1 }, { 0, 0, 1 } },
    };

    // Duplicate vertices at the UV seam so interpolation stays local to each triangle.
    vertices.reserve(3 + Rings * Sides * 6);
    const Curve centers = MakeCurve();
    Ring prev = MakeRing(centers, 0);
    for (int i = 1; i <= Rings; ++i)
    {
        const Ring next = MakeRing(centers, i);
        for (int j = 0; j < Sides; ++j)
        {
            vertices.insert(vertices.end(), {
                prev[j], prev[j + 1], next[j],
                next[j], prev[j + 1], next[j + 1]
            });
        }
        prev = next;
    }
    return vertices;
}

std::vector<uint32_t> MakeTexture()
{
    std::vector<uint32_t> pixels(TextureSize * TextureSize);
    for (uint32_t x = 0; x < TextureSize; ++x)
    {
        const float u = (x + 0.5f) / TextureSize;
        const float wave = 0.14f * sinf(XM_2PI * u);
        for (uint32_t y = 0; y < TextureSize; ++y)
        {
            const float v = (y + 0.5f) / TextureSize;
            const float stripe = v + u + wave;
            pixels[y * TextureSize + x] = SamplePalette(stripe - floorf(stripe));
        }
    }
    return pixels;
}

SceneConstants MakeConstants(const Scene& scene, float aspect)
{
    SceneConstants constants{};
    const float t = scene.time;
    const XMMATRIX world = scene.triangle ? XMMatrixIdentity() :
        XMMatrixRotationRollPitchYaw(0.30f * sinf(t * 0.8f), 0.55f * sinf(t * 0.51f), 0.22f * sinf(t * 0.65f))
        * XMMatrixTranslation(0, -0.28f, 0);
    const XMMATRIX view = XMMatrixTranslation(0, 0, 10);
    const float height = 0.59f / std::min(1.0f, aspect);
    const XMMATRIX projection = XMMatrixPerspectiveLH(height * aspect, height, 1, 30);
    XMStoreFloat4x4(&constants.world, world);
    XMStoreFloat4x4(&constants.viewProjection, view * projection);
    constants.lightPosition = { scene.light.x, scene.light.y, -4.5f };
    constants.mode = scene.mode;
    constants.cameraPosition = { 0, 0, -10 };
    constants.showEdges = scene.showEdges;
    constants.aspect = aspect;
    return constants;
}
