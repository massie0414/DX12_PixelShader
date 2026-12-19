#include "Capture.h"
#include <wincodec.h>

using Microsoft::WRL::ComPtr;

void Capture::Copy(ID3D12Device* device, ID3D12GraphicsCommandList* list, ID3D12Resource* target)
{
    const auto desc = target->GetDesc();
    device->GetCopyableFootprints(&desc, 0, 1, 0, &layout, nullptr, nullptr, nullptr);
    const UINT size = layout.Footprint.RowPitch * layout.Footprint.Height;
    buffer = CreateResource(device, BufferDesc(size), D3D12_HEAP_TYPE_READBACK,
        D3D12_RESOURCE_STATE_COPY_DEST);
    D3D12_TEXTURE_COPY_LOCATION dest{};
    dest.pResource = buffer.Get();
    dest.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dest.PlacedFootprint = layout;
    D3D12_TEXTURE_COPY_LOCATION source{};
    source.pResource = target;
    source.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    Transition(list, target, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
    list->CopyTextureRegion(&dest, 0, 0, 0, &source, nullptr);
}

void Capture::Save(const wchar_t* path)
{
    ComPtr<IWICImagingFactory> factory;
    Check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)));
    ComPtr<IWICStream> stream;
    Check(factory->CreateStream(&stream));
    Check(stream->InitializeFromFilename(path, GENERIC_WRITE));
    ComPtr<IWICBitmapEncoder> encoder;
    Check(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder));
    Check(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache));
    ComPtr<IWICBitmapFrameEncode> frame;
    Check(encoder->CreateNewFrame(&frame, nullptr));
    Check(frame->Initialize(nullptr));
    const auto& image = layout.Footprint;
    Check(frame->SetSize(image.Width, image.Height));
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
    Check(frame->SetPixelFormat(&format));
    if (format != GUID_WICPixelFormat32bppBGRA)
        throw std::runtime_error("WIC could not create a BGRA PNG.");

    void* pixels;
    Check(buffer->Map(0, nullptr, &pixels));
    const HRESULT result = frame->WritePixels(image.Height, image.RowPitch, image.Height * image.RowPitch,
        static_cast<BYTE*>(pixels));
    const D3D12_RANGE noWrite{ 0, 0 };
    buffer->Unmap(0, &noWrite);
    Check(result);
    Check(frame->Commit());
    Check(encoder->Commit());
}
