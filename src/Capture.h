#pragma once

#include "D3DHelpers.h"

// Record a GPU copy before Present, then encode the pixels after the fence completes.
class Capture
{
public:
    void Copy(ID3D12Device* device, ID3D12GraphicsCommandList* list, ID3D12Resource* target);
    void Save(const wchar_t* path);

private:
    Microsoft::WRL::ComPtr<ID3D12Resource> buffer;
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT layout{};
};
