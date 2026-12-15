#define WIN32_LEAN_AND_MEAN
#include "login_gate.h"
#include "i18n.h"
#include "supabase_auth.h"
#include "security_shield.h"
#include "logo_data.h"
#include "roboto_font.h"

#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <shlwapi.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "shlwapi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace LoginGate {

namespace {

using Microsoft::WRL::ComPtr;

enum class LoginState {
    FadeIn,
    Idle,
    FadeOutSuccess,
    FadeOutExit
};

inline ImU32 FadeColor(ImU32 col, float alpha) {
    int r = (col >> 0) & 0xFF;
    int g = (col >> 8) & 0xFF;
    int b = (col >> 16) & 0xFF;
    int a = static_cast<int>(((col >> 24) & 0xFF) * alpha);
    if (a < 0) a = 0;
    if (a > 255) a = 255;
    return IM_COL32(r, g, b, a);
}

inline float Lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

void BoxBlurHorizontal(const float* in, float* out, int w, int h, int r) {
    float inv = 1.0f / (2 * r + 1);
    for (int y = 0; y < h; ++y) {
        int row = y * w;
        float sum = 0.0f;
        for (int i = -r; i <= r; ++i) {
            int clp = (i < 0) ? 0 : (i >= w ? w - 1 : i);
            sum += in[row + clp];
        }
        for (int x = 0; x < w; ++x) {
            out[row + x] = sum * inv;
            int left = (x - r < 0) ? 0 : x - r;
            int right = (x + r + 1 >= w) ? w - 1 : x + r + 1;
            sum += in[row + right] - in[row + left];
        }
    }
}

void BoxBlurVertical(const float* in, float* out, int w, int h, int r) {
    float inv = 1.0f / (2 * r + 1);
    for (int x = 0; x < w; ++x) {
        float sum = 0.0f;
        for (int i = -r; i <= r; ++i) {
            int clp = (i < 0) ? 0 : (i >= h ? h - 1 : i);
            sum += in[clp * w + x];
        }
        for (int y = 0; y < h; ++y) {
            out[y * w + x] = sum * inv;
            int top = (y - r < 0) ? 0 : y - r;
            int bot = (y + r + 1 >= h) ? h - 1 : y + r + 1;
            sum += in[bot * w + x] - in[top * w + x];
        }
    }
}

void FastGaussianBlur(const float* in, float* out, int w, int h, int r) {
    std::vector<float> temp(static_cast<size_t>(w) * h);
    BoxBlurHorizontal(in, temp.data(), w, h, r);
    BoxBlurVertical(temp.data(), out, w, h, r);
    BoxBlurHorizontal(out, temp.data(), w, h, r);
    BoxBlurVertical(temp.data(), out, w, h, r);
    BoxBlurHorizontal(out, temp.data(), w, h, r);
    BoxBlurVertical(temp.data(), out, w, h, r);
}

HRESULT CreateSrvFromRgba(ID3D11Device* device, const void* data, UINT width, UINT height, ID3D11ShaderResourceView** outSrv) {
    if (!device || !data || !outSrv) return E_INVALIDARG;
    *outSrv = nullptr;
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA init = {};
    init.pSysMem = data;
    init.SysMemPitch = width * 4;

    ComPtr<ID3D11Texture2D> tex;
    HRESULT hr = device->CreateTexture2D(&desc, &init, &tex);
    if (FAILED(hr)) return hr;

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = desc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;
    return device->CreateShaderResourceView(tex.Get(), &srvDesc, outSrv);
}

HRESULT LoadLogoAndEffectsFromPng(
    ID3D11Device* device,
    const void* pngBytes,
    size_t pngSize,
    ID3D11ShaderResourceView** outLogoSrv,
    ID3D11ShaderResourceView** outShadowSrv,
    ID3D11ShaderResourceView** outGlowSrv,
    UINT& outWidth,
    UINT& outHeight,
    int pad
) {
    if (!device || !pngBytes || !pngSize || !outLogoSrv) return E_INVALIDARG;
    *outLogoSrv = nullptr;
    if (outShadowSrv) *outShadowSrv = nullptr;
    if (outGlowSrv) *outGlowSrv = nullptr;
    outWidth = outHeight = 0;

    ComPtr<IWICImagingFactory> factory;
    HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr)) return hr;

    ComPtr<IStream> stream(SHCreateMemStream(static_cast<const BYTE*>(pngBytes), static_cast<UINT>(pngSize)));
    if (!stream) return E_FAIL;

    ComPtr<IWICBitmapDecoder> decoder;
    hr = factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &decoder);
    if (FAILED(hr)) return hr;

    ComPtr<IWICBitmapFrameDecode> frame;
    hr = decoder->GetFrame(0, &frame);
    if (FAILED(hr)) return hr;

    ComPtr<IWICFormatConverter> conv;
    hr = factory->CreateFormatConverter(&conv);
    if (FAILED(hr)) return hr;

    hr = conv->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    if (FAILED(hr)) return hr;

    hr = conv->GetSize(&outWidth, &outHeight);
    if (FAILED(hr)) return hr;

    const UINT stride = outWidth * 4;
    const UINT bufSize = stride * outHeight;
    std::vector<BYTE> pixels(bufSize);
    hr = conv->CopyPixels(nullptr, stride, bufSize, pixels.data());
    if (FAILED(hr)) return hr;

    hr = CreateSrvFromRgba(device, pixels.data(), outWidth, outHeight, outLogoSrv);
    if (FAILED(hr)) return hr;

    int pw = static_cast<int>(outWidth) + pad * 2;
    int ph = static_cast<int>(outHeight) + pad * 2;
    std::vector<float> paddedAlpha(static_cast<size_t>(pw) * ph, 0.0f);
    for (UINT y = 0; y < outHeight; ++y) {
        for (UINT x = 0; x < outWidth; ++x) {
            paddedAlpha[(y + pad) * pw + (x + pad)] = static_cast<float>(pixels[(y * outWidth + x) * 4 + 3]) / 255.0f;
        }
    }

    if (outShadowSrv) {
        std::vector<float> shadowAlpha(static_cast<size_t>(pw) * ph);
        FastGaussianBlur(paddedAlpha.data(), shadowAlpha.data(), pw, ph, 14);
        std::vector<BYTE> shadowPixels(static_cast<size_t>(pw) * ph * 4);
        for (int i = 0; i < pw * ph; ++i) {
            float a = shadowAlpha[i] * 240.0f;
            if (a > 255.0f) a = 255.0f;
            shadowPixels[i * 4 + 0] = 0;
            shadowPixels[i * 4 + 1] = 0;
            shadowPixels[i * 4 + 2] = 0;
            shadowPixels[i * 4 + 3] = static_cast<BYTE>(a);
        }
        CreateSrvFromRgba(device, shadowPixels.data(), static_cast<UINT>(pw), static_cast<UINT>(ph), outShadowSrv);
    }

    if (outGlowSrv) {
        std::vector<float> glowAlpha(static_cast<size_t>(pw) * ph);
        FastGaussianBlur(paddedAlpha.data(), glowAlpha.data(), pw, ph, 24);
        std::vector<BYTE> glowPixels(static_cast<size_t>(pw) * ph * 4);
        for (int i = 0; i < pw * ph; ++i) {
            float a = glowAlpha[i] * 200.0f;
            if (a > 255.0f) a = 255.0f;
            glowPixels[i * 4 + 0] = 230;
            glowPixels[i * 4 + 1] = 20;
            glowPixels[i * 4 + 2] = 35;
            glowPixels[i * 4 + 3] = static_cast<BYTE>(a);
        }
        CreateSrvFromRgba(device, glowPixels.data(), static_cast<UINT>(pw), static_cast<UINT>(ph), outGlowSrv);
    }

    return S_OK;
}

void DrawFallbackLogo(ImDrawList* draw, ImVec2 center, float size, float alpha) {
    if (!draw || alpha <= 0.0f) return;
    float w = size * 0.94f;
    float h = size * 1.04f;
    ImVec2 p_tl_out(center.x - w * 0.50f, center.y - h * 0.48f);
    ImVec2 p_tl_in(center.x - w * 0.20f, center.y - h * 0.48f);
    ImVec2 p_tr_in(center.x + w * 0.20f, center.y - h * 0.48f);
    ImVec2 p_tr_out(center.x + w * 0.50f, center.y - h * 0.48f);
    ImVec2 p_in_apex(center.x, center.y + h * 0.16f);
    ImVec2 p_bot_apex(center.x, center.y + h * 0.50f);

    ImVec2 left_pts[4] = { p_tl_out, p_tl_in, p_in_apex, p_bot_apex };
    draw->AddConvexPolyFilled(left_pts, 4, FadeColor(IM_COL32(185, 10, 20, 255), alpha));
    ImVec2 right_pts[4] = { p_tr_in, p_tr_out, p_bot_apex, p_in_apex };
    draw->AddConvexPolyFilled(right_pts, 4, FadeColor(IM_COL32(225, 20, 34, 255), alpha));
}

void DrawLogoWithShading(
    ImDrawList* draw,
    ImVec2 center,
    float target_width,
    float alpha,
    ID3D11ShaderResourceView* logoSrv,
    ID3D11ShaderResourceView* shadowSrv,
    ID3D11ShaderResourceView* glowSrv,
    UINT orig_w,
    UINT orig_h,
    int pad
) {
    if (!draw || alpha <= 0.0f) return;
    if (!logoSrv) {
        DrawFallbackLogo(draw, center, 44.0f, alpha);
        return;
    }

    float aspect = (orig_h > 0 && orig_w > 0) ? (static_cast<float>(orig_w) / static_cast<float>(orig_h)) : (1158.0f / 316.0f);
    float w = target_width;
    float h = target_width / aspect;
    ImVec2 p_min(center.x - w * 0.5f, center.y - h * 0.5f);
    ImVec2 p_max(center.x + w * 0.5f, center.y + h * 0.5f);
    float pad_w = (orig_w > 0) ? (w * (static_cast<float>(pad) / static_cast<float>(orig_w))) : 0.0f;
    float pad_h = (orig_h > 0) ? (h * (static_cast<float>(pad) / static_cast<float>(orig_h))) : 0.0f;
    ImVec2 pad_min(p_min.x - pad_w, p_min.y - pad_h);
    ImVec2 pad_max(p_max.x + pad_w, p_max.y + pad_h);

    if (glowSrv) {
        draw->AddImage(reinterpret_cast<ImTextureID>(glowSrv), pad_min, pad_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), FadeColor(IM_COL32(255, 255, 255, 150), alpha));
    }
    if (shadowSrv) {
        ImVec2 s_min(pad_min.x, pad_min.y + 4.5f);
        ImVec2 s_max(pad_max.x, pad_max.y + 4.5f);
        draw->AddImage(reinterpret_cast<ImTextureID>(shadowSrv), s_min, s_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), FadeColor(IM_COL32(255, 255, 255, 220), alpha));
    }
    draw->AddImage(reinterpret_cast<ImTextureID>(logoSrv), p_min, p_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), FadeColor(IM_COL32(255, 255, 255, 255), alpha));
}

void DrawCloseIcon(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
    float r = size * 0.5f;
    draw->AddLine(ImVec2(center.x - r, center.y - r), ImVec2(center.x + r, center.y + r), col, 1.5f);
    draw->AddLine(ImVec2(center.x + r, center.y - r), ImVec2(center.x - r, center.y + r), col, 1.5f);
}

void DrawSpinner(ImDrawList* draw, ImVec2 center, float radius, float thickness, ImU32 col, float time) {
    const int segments = 24;
    const float start = time * 6.5f;
    const float span = 4.2f;
    draw->PathClear();
    for (int i = 0; i <= segments; ++i) {
        float a = start + (static_cast<float>(i) / static_cast<float>(segments)) * span;
        draw->PathLineTo(ImVec2(center.x + cosf(a) * radius, center.y + sinf(a) * radius));
    }
    draw->PathStroke(col, 0, thickness);
}

struct GateWindowCtx {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGISwapChain* swapchain = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    UINT resizeW = 0;
    UINT resizeH = 0;
    bool closed = false;
};

GateWindowCtx g_ctx{};

void CreateRenderTarget() {
    if (!g_ctx.swapchain || !g_ctx.device) return;
    ComPtr<ID3D11Texture2D> back;
    if (SUCCEEDED(g_ctx.swapchain->GetBuffer(0, IID_PPV_ARGS(&back))) && back) {
        g_ctx.device->CreateRenderTargetView(back.Get(), nullptr, &g_ctx.rtv);
    }
}

void CleanupRenderTarget() {
    if (g_ctx.rtv) {
        g_ctx.rtv->Release();
        g_ctx.rtv = nullptr;
    }
}

bool CreateDeviceD3D(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    D3D_FEATURE_LEVEL lvl{};
    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2, D3D11_SDK_VERSION,
        &sd, &g_ctx.swapchain, &g_ctx.device, &lvl, &g_ctx.context);
    if (FAILED(hr)) {
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2, D3D11_SDK_VERSION,
            &sd, &g_ctx.swapchain, &g_ctx.device, &lvl, &g_ctx.context);
    }
    if (FAILED(hr)) return false;

    CreateRenderTarget();
    return g_ctx.rtv != nullptr;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_ctx.swapchain) { g_ctx.swapchain->Release(); g_ctx.swapchain = nullptr; }
    if (g_ctx.context) { g_ctx.context->Release(); g_ctx.context = nullptr; }
    if (g_ctx.device) { g_ctx.device->Release(); g_ctx.device = nullptr; }
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    switch (msg) {
    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED) {
            g_ctx.resizeW = static_cast<UINT>(LOWORD(lParam));
            g_ctx.resizeH = static_cast<UINT>(HIWORD(lParam));
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
    case WM_CLOSE:
        g_ctx.closed = true;
        return 0;
    case WM_DESTROY:
        g_ctx.closed = true;
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

}

bool Run() {
    g_ctx = {};
    HRESULT coHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    bool comInit = (coHr == S_OK || coHr == S_FALSE);

    const int targetW = 680;
    const int targetH = 440;
    const int screenW = GetSystemMetrics(SM_CXSCREEN);
    const int screenH = GetSystemMetrics(SM_CYSCREEN);
    const int posX = (screenW > targetW) ? (screenW - targetW) / 2 : 100;
    const int posY = (screenH > targetH) ? (screenH - targetH) / 2 : 100;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"AnyDeskAuthWnd";
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        wc.lpszClassName, L"AnyDesk", WS_POPUP,
        posX, posY, targetW, targetH,
        nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd) {
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        if (comInit) CoUninitialize();
        return false;
    }

    HRGN hRgn = CreateRoundRectRgn(0, 0, targetW + 1, targetH + 1, 32, 32);
    SetWindowRgn(hwnd, hRgn, TRUE);

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        DestroyWindow(hwnd);
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        if (comInit) CoUninitialize();
        return false;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_ctx.device, g_ctx.context);

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;

    ImFontConfig fontCfg;
    fontCfg.OversampleH = 3;
    fontCfg.OversampleV = 3;
    fontCfg.PixelSnapH = true;
    fontCfg.FontDataOwnedByAtlas = false;

    static const ImWchar glyph_ranges[] = {
        0x0020, 0x00FF,
        0x0100, 0x017F,
        0x0400, 0x052F,
        0x2000, 0x206F,
        0x2190, 0x21FF,
        0
    };

    ImFont* font_regular = io.Fonts->AddFontFromMemoryTTF((void*)Fonts::k_roboto_regular, sizeof(Fonts::k_roboto_regular), 16.0f, &fontCfg, glyph_ranges);
    ImFont* font_sub = io.Fonts->AddFontFromMemoryTTF((void*)Fonts::k_roboto_medium, sizeof(Fonts::k_roboto_medium), 14.0f, &fontCfg, glyph_ranges);
    ImFont* font_bold = io.Fonts->AddFontFromMemoryTTF((void*)Fonts::k_roboto_bold, sizeof(Fonts::k_roboto_bold), 17.0f, &fontCfg, glyph_ranges);
    if (!font_regular) font_regular = io.Fonts->AddFontDefault();
    if (!font_sub) font_sub = font_regular;
    if (!font_bold) font_bold = font_regular;

    ID3D11ShaderResourceView* logoSrv = nullptr;
    ID3D11ShaderResourceView* shadowSrv = nullptr;
    ID3D11ShaderResourceView* glowSrv = nullptr;
    UINT logoW = 0, logoH = 0;
    const int pad = 64;
    LoadLogoAndEffectsFromPng(g_ctx.device, cs2::k_logo_png, sizeof(cs2::k_logo_png), &logoSrv, &shadowSrv, &glowSrv, logoW, logoH, pad);

    LoginState state = LoginState::FadeIn;
    float animTime = 0.0f;
    float alpha = 0.0f;
    const float fadeSpeed = 3.5f;
    float inputFocusT = 0.0f;
    float btnHoverT = 0.0f;
    bool verifyPending = false;
    bool statusSuccess = false;
    float statusTimer = 0.0f;
    char statusMessage[256] = {};
    char userId[128] = {};

    bool running = true;
    bool granted = false;
    auto lastTime = std::chrono::high_resolution_clock::now();

    SupabaseAuth::Get().WarmupAsync();

    while (running) {
        Security::Shield::VerifyHeartbeat();

        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT || g_ctx.closed) {
                running = false;
            }
        }
        if (!running || g_ctx.closed) break;

        if ((GetAsyncKeyState(VK_DELETE) & 0x8000) != 0 && state != LoginState::FadeOutExit) {
            state = LoginState::FadeOutExit;
        }

        if (g_ctx.resizeW != 0 && g_ctx.resizeH != 0) {
            CleanupRenderTarget();
            g_ctx.swapchain->ResizeBuffers(0, g_ctx.resizeW, g_ctx.resizeH, DXGI_FORMAT_UNKNOWN, 0);
            g_ctx.resizeW = g_ctx.resizeH = 0;
            CreateRenderTarget();
        }

        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        if (dt > 0.1f) dt = 0.1f;
        animTime += dt;

        SupabaseAuth& auth = SupabaseAuth::Get();
        if (verifyPending && !auth.IsChecking()) {
            verifyPending = false;
            if (auth.IsAuthenticated()) {
                snprintf(statusMessage, sizeof(statusMessage), "%s", auth.GetStatusMessage().c_str());
                statusSuccess = true;
                statusTimer = 2.0f;
                state = LoginState::FadeOutSuccess;
            } else {
                snprintf(statusMessage, sizeof(statusMessage), "%s", auth.GetStatusMessage().c_str());
                statusSuccess = false;
                statusTimer = 6.0f;
            }
        }

        switch (state) {
        case LoginState::FadeIn:
            alpha += dt * fadeSpeed;
            if (alpha >= 1.0f) {
                alpha = 1.0f;
                state = LoginState::Idle;
            }
            break;
        case LoginState::Idle:
            alpha = 1.0f;
            break;
        case LoginState::FadeOutExit:
            alpha -= dt * (fadeSpeed * 1.3f);
            if (alpha <= 0.0f) {
                alpha = 0.0f;
                granted = false;
                running = false;
            }
            break;
        case LoginState::FadeOutSuccess:
            alpha -= dt * (fadeSpeed * 1.1f);
            if (alpha <= 0.0f) {
                alpha = 0.0f;
                granted = auth.IsAuthenticated();
                running = false;
            }
            break;
        }

        if (statusTimer > 0.0f) statusTimer -= dt;

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(20, 20, 26, 255));

        ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse;

        ImVec2 login_sz(static_cast<float>(targetW), static_cast<float>(targetH));
        ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Always);
        ImGui::SetNextWindowSize(login_sz, ImGuiCond_Always);

        if (ImGui::Begin("##LoginWindow", nullptr, flags)) {
            ImVec2 win_pos = ImGui::GetWindowPos();
            ImDrawList* draw = ImGui::GetWindowDrawList();

            draw->AddRectFilled(win_pos, ImVec2(win_pos.x + login_sz.x, win_pos.y + login_sz.y),
                FadeColor(IM_COL32(8, 8, 11, 255), alpha), 16.0f);
            draw->AddRect(win_pos, ImVec2(win_pos.x + login_sz.x, win_pos.y + login_sz.y),
                FadeColor(IM_COL32(20, 20, 26, 255), alpha), 16.0f, 0, 1.0f);

            ImRect drag_area(win_pos, ImVec2(win_pos.x + login_sz.x, win_pos.y + 55.0f));
            if (ImGui::IsMouseClicked(0) && ImGui::IsMouseHoveringRect(drag_area.Min, drag_area.Max)) {
                if (!ImGui::IsAnyItemHovered() && !ImGui::IsAnyItemActive()) {
                    ReleaseCapture();
                    SendMessageW(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
                }
            }

            {
                static const char* kLangCodes[] = { "EN", "PT", "ES" };
                const float pill_w = 28.0f;
                const float pill_h = 20.0f;
                const float pill_gap = 4.0f;
                const float base_x = win_pos.x + 16.0f;
                const float base_y = win_pos.y + 14.0f;
                int cur_lang = i18n::GetLanguage();

                if (font_sub) ImGui::PushFont(font_sub);
                for (int li = 0; li < 3; ++li) {
                    ImVec2 p_min(base_x + li * (pill_w + pill_gap), base_y);
                    ImVec2 p_max(p_min.x + pill_w, p_min.y + pill_h);
                    bool hov = ImGui::IsMouseHoveringRect(p_min, p_max);
                    bool act = (cur_lang == li);
                    if (hov && ImGui::IsMouseClicked(0)) {
                        i18n::SetLanguage(li);
                    }
                    ImU32 bg = act ? IM_COL32(229, 9, 20, 220) : (hov ? IM_COL32(30, 30, 38, 220) : IM_COL32(16, 16, 22, 200));
                    ImU32 brd = act ? IM_COL32(255, 50, 65, 230) : IM_COL32(38, 38, 48, 220);
                    ImU32 txt = act ? IM_COL32(255, 255, 255, 255) : (hov ? IM_COL32(220, 220, 230, 255) : IM_COL32(130, 130, 140, 255));
                    draw->AddRectFilled(p_min, p_max, FadeColor(bg, alpha), 5.0f);
                    draw->AddRect(p_min, p_max, FadeColor(brd, alpha), 5.0f, 0, 1.0f);
                    ImVec2 tsz = ImGui::CalcTextSize(kLangCodes[li]);
                    draw->AddText(ImVec2(p_min.x + (pill_w - tsz.x) * 0.5f, p_min.y + (pill_h - tsz.y) * 0.5f), FadeColor(txt, alpha), kLangCodes[li]);
                }
                if (font_sub) ImGui::PopFont();
            }

            float center_x = win_pos.x + login_sz.x * 0.5f;
            float logo_center_y = win_pos.y + 95.0f;
            float logo_draw_w = 280.0f;

            DrawLogoWithShading(draw, ImVec2(center_x, logo_center_y), logo_draw_w, alpha, logoSrv, shadowSrv, glowSrv, logoW, logoH, pad);

            float logo_aspect = (logoH > 0 && logoW > 0) ? (static_cast<float>(logoW) / static_cast<float>(logoH)) : (1158.0f / 316.0f);
            float logo_draw_h = logo_draw_w / logo_aspect;

            float card_w = 420.0f;
            float card_x = center_x - card_w * 0.5f;
            float card_y = logo_center_y + logo_draw_h * 0.5f + 25.0f;
            float card_h = 190.0f;
            ImVec2 card_min(card_x, card_y);
            ImVec2 card_max(card_x + card_w, card_y + card_h);
            draw->AddRectFilled(card_min, card_max, FadeColor(IM_COL32(6, 6, 8, 255), alpha), 8.0f);

            float input_w = card_w - 60.0f;
            float input_h = 42.0f;
            float cur_elem_y = card_y + 22.0f;

            const char* label_text = i18n::T(i18n::Key::LoginPrompt);
            if (font_regular) ImGui::PushFont(font_regular);
            ImVec2 label_sz = ImGui::CalcTextSize(label_text);
            float label_x = card_x + 30.0f + (input_w - label_sz.x) * 0.5f;
            draw->AddText(ImVec2(label_x, cur_elem_y), FadeColor(IM_COL32(180, 180, 185, 255), alpha), label_text);
            if (font_regular) ImGui::PopFont();

            cur_elem_y += label_sz.y + 12.0f;
            ImVec2 input_pos(card_x + 30.0f, cur_elem_y);
            ImRect input_bb(input_pos, ImVec2(input_pos.x + input_w, input_pos.y + input_h));

            ImGui::SetCursorScreenPos(input_pos);
            ImGui::PushItemWidth(input_w);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 7.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(15.0f, 12.0f));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);

            bool isChecking = auth.IsChecking();
            bool input_active = !isChecking && (ImGui::GetActiveID() == ImGui::GetID("##id_input"));
            bool input_hover = !isChecking && ImGui::IsMouseHoveringRect(input_bb.Min, input_bb.Max);

            float target_input_anim = input_active ? 1.0f : (input_hover ? 0.4f : 0.0f);
            inputFocusT = Lerp(inputFocusT, target_input_anim, 1.0f - expf(-18.0f * dt));

            ImU32 col_input_border = FadeColor(
                inputFocusT > 0.01f
                    ? IM_COL32(static_cast<int>(Lerp(35.0f, 200.0f, inputFocusT)),
                               static_cast<int>(Lerp(5.0f, 20.0f, inputFocusT)),
                               static_cast<int>(Lerp(8.0f, 30.0f, inputFocusT)), 255)
                    : IM_COL32(25, 5, 8, 255),
                alpha);

            ImGui::PushStyleColor(ImGuiCol_FrameBg, FadeColor(IM_COL32(10, 10, 12, 255), alpha));
            ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, FadeColor(IM_COL32(15, 15, 18, 255), alpha));
            ImGui::PushStyleColor(ImGuiCol_FrameBgActive, FadeColor(IM_COL32(15, 12, 15, 255), alpha));
            ImGui::PushStyleColor(ImGuiCol_Border, col_input_border);
            ImGui::PushStyleColor(ImGuiCol_Text, FadeColor(IM_COL32(230, 230, 230, 255), alpha));

            if (font_regular) ImGui::PushFont(font_regular);
            ImGuiInputTextFlags input_flags = ImGuiInputTextFlags_EnterReturnsTrue;
            if (isChecking) input_flags |= ImGuiInputTextFlags_ReadOnly;
            bool enter_pressed = ImGui::InputTextWithHint("##id_input", i18n::T(i18n::Key::LoginHint), userId, sizeof(userId), input_flags);
            if (font_regular) ImGui::PopFont();

            ImGui::PopStyleColor(5);
            ImGui::PopStyleVar(3);
            ImGui::PopItemWidth();

            cur_elem_y += input_h + 22.0f;

            float btn_w = input_w;
            float btn_h = 42.0f;
            ImVec2 btn_pos(card_x + 30.0f, cur_elem_y);
            ImRect btn_bb(btn_pos, ImVec2(btn_pos.x + btn_w, btn_pos.y + btn_h));

            bool btn_hovered = !isChecking && ImGui::IsMouseHoveringRect(btn_bb.Min, btn_bb.Max);
            bool btn_clicked = btn_hovered && ImGui::IsMouseClicked(0);

            float target_hover = btn_hovered ? 1.0f : 0.0f;
            btnHoverT = Lerp(btnHoverT, target_hover, 1.0f - expf(-18.0f * dt));

            if (btnHoverT > 0.01f && !isChecking) {
                draw->AddRect(
                    ImVec2(btn_bb.Min.x - 3.0f, btn_bb.Min.y - 3.0f),
                    ImVec2(btn_bb.Max.x + 3.0f, btn_bb.Max.y + 3.0f),
                    FadeColor(IM_COL32(220, 20, 30, static_cast<int>(65.0f * btnHoverT)), alpha),
                    9.0f, 0, 2.0f);
            }

            ImU32 col_btn_l = isChecking
                ? FadeColor(IM_COL32(70, 5, 10, 255), alpha)
                : FadeColor(IM_COL32(static_cast<int>(Lerp(140, 180, btnHoverT)), 10, 15, 255), alpha);
            ImU32 col_btn_r = isChecking
                ? FadeColor(IM_COL32(70, 5, 10, 255), alpha)
                : FadeColor(IM_COL32(static_cast<int>(Lerp(90, 120, btnHoverT)), 5, 8, 255), alpha);

            draw->AddRectFilledMultiColor(btn_bb.Min, btn_bb.Max, col_btn_l, col_btn_r, col_btn_r, col_btn_l);
            draw->AddRect(btn_bb.Min, btn_bb.Max, FadeColor(IM_COL32(220, 40, 55, 150), alpha), 7.0f, 0, 1.0f);

            const char* btn_label = isChecking ? i18n::T(i18n::Key::LoginVerifying) : i18n::T(i18n::Key::LoginButton);
            if (font_bold) ImGui::PushFont(font_bold);
            ImVec2 btn_text_sz = ImGui::CalcTextSize(btn_label);
            float content_offset = isChecking ? 12.0f : 0.0f;
            ImVec2 btn_text_pos(
                btn_bb.Min.x + (btn_w - btn_text_sz.x) * 0.5f + content_offset,
                btn_bb.Min.y + (btn_h - btn_text_sz.y) * 0.5f);

            if (isChecking) {
                DrawSpinner(draw, ImVec2(btn_text_pos.x - 16.0f, btn_bb.Min.y + btn_h * 0.5f), 7.0f, 2.0f, FadeColor(IM_COL32(255, 255, 255, 235), alpha), animTime);
            }
            draw->AddText(btn_text_pos, FadeColor(IM_COL32(245, 245, 245, 255), alpha), btn_label);
            if (font_bold) ImGui::PopFont();

            if ((btn_clicked || enter_pressed) && state == LoginState::Idle && !isChecking) {
                verifyPending = true;
                statusMessage[0] = '\0';
                statusTimer = 0.0f;
                auth.VerifyAsync(userId);
            }

            if (statusTimer > 0.0f && statusMessage[0] != '\0') {
                if (font_sub) ImGui::PushFont(font_sub);
                ImU32 col_status = statusSuccess ? IM_COL32(80, 225, 120, 255) : IM_COL32(255, 70, 80, 255);
                ImVec2 st_sz = ImGui::CalcTextSize(statusMessage, nullptr, false, card_w - 28.0f);
                ImVec2 st_pos(center_x - st_sz.x * 0.5f, card_max.y - st_sz.y - 12.0f);
                draw->AddText(ImGui::GetFont(), ImGui::GetFontSize(), st_pos, FadeColor(col_status, alpha), statusMessage, nullptr, card_w - 28.0f);
                if (font_sub) ImGui::PopFont();
            }
        }
        ImGui::End();

        ImGui::PopStyleColor(2);
        ImGui::PopStyleVar(5);

        ImGui::Render();
        const float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        g_ctx.context->OMSetRenderTargets(1, &g_ctx.rtv, nullptr);
        g_ctx.context->ClearRenderTargetView(g_ctx.rtv, clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        g_ctx.swapchain->Present(1, 0);
    }

    if (logoSrv) logoSrv->Release();
    if (shadowSrv) shadowSrv->Release();
    if (glowSrv) glowSrv->Release();

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    MSG drainMsg;
    while (PeekMessageW(&drainMsg, nullptr, WM_QUIT, WM_QUIT, PM_REMOVE)) {}

    if (comInit) CoUninitialize();
    return granted;
}

}
