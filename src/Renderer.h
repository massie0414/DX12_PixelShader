#pragma once

#include "D3DHelpers.h"
#include "Scene.h"
#include <dxgi1_6.h>
#include <array>

class Renderer
{
public:
    Renderer(HWND window, UINT width, UINT height, bool useWarp);
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void Resize(UINT width, UINT height);
    void Draw(const Scene& scene, const wchar_t* capturePath = nullptr);
    bool UsesWarp() const { return warp; }

private:
    template<class T> using ComPtr = Microsoft::WRL::ComPtr<T>;
    static constexpr UINT FrameCount = 2;
    struct Frame
    {
        ComPtr<ID3D12CommandAllocator> allocator;
        ComPtr<ID3D12Resource> target;
        D3D12_CPU_DESCRIPTOR_HANDLE rtv{};
        UINT64 finished = 0;
    };

    void CreatePipeline();
    void UploadAssets();
    void CreateTargets();
    void Execute();
    UINT64 Signal();
    void Wait(UINT64 value);

    UINT width, height;
    bool warp;
    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<IDXGISwapChain3> swapChain;
    std::array<Frame, FrameCount> frames;
    ComPtr<ID3D12GraphicsCommandList> list;
    ComPtr<ID3D12Fence> fence;
    UINT64 lastSignal = 0;
    ComPtr<ID3D12DescriptorHeap> rtvHeap, dsvHeap, srvHeap;
    ComPtr<ID3D12Resource> depth, vertices, texture;
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> background, foreground;
    D3D12_VERTEX_BUFFER_VIEW vertexView{};
    UINT vertexCount = 0;
};
