#pragma once

#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <format>
#include <source_location>
#include <stdexcept>

inline void Check(HRESULT result, std::source_location at = std::source_location::current())
{
    if (FAILED(result))
    {
        throw std::runtime_error(std::format("{} (line {}), HRESULT 0x{:08X}",
            at.function_name(), at.line(), static_cast<unsigned long>(result)));
    }
}

inline Microsoft::WRL::ComPtr<ID3D12Resource> CreateResource(
    ID3D12Device* device, const D3D12_RESOURCE_DESC& desc, D3D12_HEAP_TYPE heapType,
    D3D12_RESOURCE_STATES initialState, const D3D12_CLEAR_VALUE* clear = nullptr)
{
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = heapType;
    heap.CreationNodeMask = heap.VisibleNodeMask = 1;
    Microsoft::WRL::ComPtr<ID3D12Resource> resource;
    Check(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
        initialState, clear, IID_PPV_ARGS(&resource)));
    return resource;
}

inline D3D12_RESOURCE_DESC BufferDesc(UINT64 bytes)
{
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = bytes;
    desc.Height = desc.DepthOrArraySize = desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    return desc;
}

inline void Transition(ID3D12GraphicsCommandList* list, ID3D12Resource* resource,
    D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition = { resource, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, before, after };
    list->ResourceBarrier(1, &barrier);
}
