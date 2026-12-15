#pragma once
#include <d3d11.h>
#include <cstddef>

HRESULT CreateSrvFromPngMemory(
    ID3D11Device* device,
    const void* pngBytes, size_t pngSize,
    ID3D11ShaderResourceView** outSrv,
    UINT& outWidth, UINT& outHeight);
