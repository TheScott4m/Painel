#include "logo_texture.h"
#include <wincodec.h>
#include <wrl/client.h>
#include <shlwapi.h>
#include <vector>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "shlwapi.lib")

using Microsoft::WRL::ComPtr;

HRESULT CreateSrvFromPngMemory(
    ID3D11Device* device,
    const void* pngBytes, size_t pngSize,
    ID3D11ShaderResourceView** outSrv,
    UINT& outWidth, UINT& outHeight)
{
    if (!device || !pngBytes || !pngSize || !outSrv)
        return E_INVALIDARG;

    *outSrv = nullptr;
    outWidth = outHeight = 0;

    HRESULT coHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool shouldUninit = (coHr == S_OK || coHr == S_FALSE);

    ComPtr<IWICImagingFactory> factory;
    HRESULT hr = CoCreateInstance(
        CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr)) {
        if (shouldUninit) CoUninitialize();
        return hr;
    }

    auto cleanup = [&]() {
        factory.Reset();
        if (shouldUninit) CoUninitialize();
    };

    ComPtr<IStream> stream(SHCreateMemStream(
        static_cast<const BYTE*>(pngBytes), static_cast<UINT>(pngSize)));
    if (!stream) { cleanup(); return E_FAIL; }

    ComPtr<IWICBitmapDecoder> decoder;
    hr = factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &decoder);
    if (FAILED(hr)) { cleanup(); return hr; }

    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, &frame);
    if (FAILED(hr)) { cleanup(); return hr; }

    ComPtr<IWICFormatConverter> conv;
    hr = factory->CreateFormatConverter(&conv);
    if (FAILED(hr)) { cleanup(); return hr; }

    hr = conv->Initialize(
        frame.Get(), GUID_WICPixelFormat32bppRGBA,
        WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) { cleanup(); return hr; }

    hr = conv->GetSize(&outWidth, &outHeight);
    if (FAILED(hr)) { cleanup(); return hr; }

    const UINT stride = outWidth * 4;
    const UINT bufSize = stride * outHeight;
    std::vector<BYTE> pixels(bufSize);

    hr = conv->CopyPixels(nullptr, stride, bufSize, pixels.data());
    if (FAILED(hr)) { cleanup(); return hr; }

    conv.Reset();
    frame.Reset();
    decoder.Reset();
    stream.Reset();
    cleanup();

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = outWidth;
    desc.Height = outHeight;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA init = {};
    init.pSysMem = pixels.data();
    init.SysMemPitch = stride;

    ComPtr<ID3D11Texture2D> tex;
    hr = device->CreateTexture2D(&desc, &init, &tex);
    if (FAILED(hr)) return hr;

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = desc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    return device->CreateShaderResourceView(tex.Get(), &srvDesc, outSrv);
}
