#include "icons.h"
#include "tab_icons_bytes.h"
#include <cmath>
#include <d3d11.h>

namespace Icons {
    static ID3D11ShaderResourceView* g_srv_mouse = nullptr;
    static ID3D11ShaderResourceView* g_srv_eye = nullptr;
    static ID3D11ShaderResourceView* g_srv_lightning = nullptr;
    static ID3D11ShaderResourceView* g_srv_settings = nullptr;

    static ID3D11ShaderResourceView* CreateSrvFromRgba(ID3D11Device* device, const uint8_t* rgba, int width, int height) {
        if (!device || !rgba || width <= 0 || height <= 0) return nullptr;

        D3D11_TEXTURE2D_DESC desc = {};
        desc.Width = width;
        desc.Height = height;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

        D3D11_SUBRESOURCE_DATA initData = {};
        initData.pSysMem = rgba;
        initData.SysMemPitch = width * 4;

        ID3D11Texture2D* tex = nullptr;
        if (FAILED(device->CreateTexture2D(&desc, &initData, &tex)) || !tex)
            return nullptr;

        ID3D11ShaderResourceView* srv = nullptr;
        device->CreateShaderResourceView(tex, nullptr, &srv);
        tex->Release();
        return srv;
    }

    void Initialize(ID3D11Device* device) {
        if (!device) return;
        if (!g_srv_mouse) {
            g_srv_mouse = CreateSrvFromRgba(device, TabIconBytes::k_mouse_rgba, TabIconBytes::k_icon_width, TabIconBytes::k_icon_height);
        }
        if (!g_srv_eye) {
            g_srv_eye = CreateSrvFromRgba(device, TabIconBytes::k_eye_rgba, TabIconBytes::k_icon_width, TabIconBytes::k_icon_height);
        }
        if (!g_srv_lightning) {
            g_srv_lightning = CreateSrvFromRgba(device, TabIconBytes::k_lightning_rgba, TabIconBytes::k_icon_width, TabIconBytes::k_icon_height);
        }
        if (!g_srv_settings) {
            g_srv_settings = CreateSrvFromRgba(device, TabIconBytes::k_settings_rgba, TabIconBytes::k_icon_width, TabIconBytes::k_icon_height);
        }
    }

    void Shutdown() {
        if (g_srv_mouse) { g_srv_mouse->Release(); g_srv_mouse = nullptr; }
        if (g_srv_eye) { g_srv_eye->Release(); g_srv_eye = nullptr; }
        if (g_srv_lightning) { g_srv_lightning->Release(); g_srv_lightning = nullptr; }
        if (g_srv_settings) { g_srv_settings->Release(); g_srv_settings = nullptr; }
    }

    void DrawLogoV(ImDrawList* draw, ImVec2 center, float size) {
        float w = size * 0.94f;
        float h = size * 1.04f;

        ImVec2 p_tl_out(center.x - w * 0.50f, center.y - h * 0.48f);
        ImVec2 p_tl_in(center.x - w * 0.20f, center.y - h * 0.48f);
        ImVec2 p_tr_in(center.x + w * 0.20f, center.y - h * 0.48f);
        ImVec2 p_tr_out(center.x + w * 0.50f, center.y - h * 0.48f);
        ImVec2 p_in_apex(center.x, center.y + h * 0.16f);
        ImVec2 p_bot_apex(center.x, center.y + h * 0.50f);

        draw->AddLine(p_tl_out, p_bot_apex, IM_COL32(235, 20, 35, 40), 6.0f);
        draw->AddLine(p_tr_out, p_bot_apex, IM_COL32(235, 20, 35, 40), 6.0f);
        draw->AddLine(p_tl_out, p_bot_apex, IM_COL32(255, 40, 55, 80), 2.5f);
        draw->AddLine(p_tr_out, p_bot_apex, IM_COL32(255, 40, 55, 80), 2.5f);

        ImVec2 left_pts[4] = { p_tl_out, p_tl_in, p_in_apex, p_bot_apex };
        draw->AddConvexPolyFilled(left_pts, 4, IM_COL32(200, 12, 24, 255));

        ImVec2 right_pts[4] = { p_tr_in, p_tr_out, p_bot_apex, p_in_apex };
        draw->AddConvexPolyFilled(right_pts, 4, IM_COL32(238, 22, 38, 255));

        ImVec2 left_core[4] = {
            ImVec2(center.x - w * 0.40f, center.y - h * 0.44f),
            ImVec2(center.x - w * 0.24f, center.y - h * 0.44f),
            ImVec2(center.x - w * 0.04f, center.y + h * 0.14f),
            ImVec2(center.x - w * 0.04f, center.y + h * 0.38f)
        };
        draw->AddConvexPolyFilled(left_core, 4, IM_COL32(230, 25, 40, 180));

        ImVec2 right_core[4] = {
            ImVec2(center.x + w * 0.24f, center.y - h * 0.44f),
            ImVec2(center.x + w * 0.40f, center.y - h * 0.44f),
            ImVec2(center.x + w * 0.04f, center.y + h * 0.38f),
            ImVec2(center.x + w * 0.04f, center.y + h * 0.14f)
        };
        draw->AddConvexPolyFilled(right_core, 4, IM_COL32(255, 60, 75, 200));

        draw->AddLine(p_tl_out, p_tl_in, IM_COL32(255, 60, 75, 240), 1.0f);
        draw->AddLine(p_tr_in, p_tr_out, IM_COL32(255, 80, 95, 255), 1.0f);
        draw->AddLine(p_tl_out, p_bot_apex, IM_COL32(255, 45, 60, 220), 1.0f);
        draw->AddLine(p_tr_out, p_bot_apex, IM_COL32(255, 55, 70, 240), 1.0f);
        draw->AddLine(p_tl_in, p_in_apex, IM_COL32(255, 75, 90, 200), 1.0f);
        draw->AddLine(p_tr_in, p_in_apex, IM_COL32(255, 95, 110, 240), 1.0f);
        draw->AddLine(p_in_apex, p_bot_apex, IM_COL32(255, 130, 145, 230), 1.2f);
    }

    void DrawIconCombat(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        if (g_srv_mouse) {
            DrawIconMouse(draw, center, size, col);
            return;
        }
        draw->AddCircleFilled(ImVec2(center.x - size * 0.15f, center.y - size * 0.20f), size * 0.15f, col);

        ImVec2 t_pts[4] = {
            ImVec2(center.x - size * 0.36f, center.y + size * 0.35f),
            ImVec2(center.x - size * 0.30f, center.y - size * 0.02f),
            ImVec2(center.x + size * 0.00f, center.y - size * 0.02f),
            ImVec2(center.x + size * 0.06f, center.y + size * 0.35f)
        };
        draw->AddConvexPolyFilled(t_pts, 4, col);

        draw->AddCircleFilled(ImVec2(center.x + size * 0.18f, center.y - size * 0.14f), size * 0.12f, col);

        ImVec2 t2_pts[4] = {
            ImVec2(center.x + size * 0.04f, center.y + size * 0.35f),
            ImVec2(center.x + size * 0.08f, center.y + size * 0.02f),
            ImVec2(center.x + size * 0.28f, center.y + size * 0.02f),
            ImVec2(center.x + size * 0.34f, center.y + size * 0.35f)
        };
        draw->AddConvexPolyFilled(t2_pts, 4, col);
    }

    void DrawIconVisuals(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        if (g_srv_eye) {
            DrawIconEye(draw, center, size, col);
            return;
        }
        draw->AddCircle(ImVec2(center.x - size * 0.22f, center.y + size * 0.05f), size * 0.20f, col, 16, 1.6f);
        draw->AddCircle(ImVec2(center.x + size * 0.22f, center.y + size * 0.05f), size * 0.20f, col, 16, 1.6f);
        draw->AddLine(ImVec2(center.x - size * 0.08f, center.y - size * 0.02f), ImVec2(center.x + size * 0.08f, center.y - size * 0.02f), col, 1.6f);
        draw->AddRectFilled(ImVec2(center.x - size * 0.30f, center.y - size * 0.30f), ImVec2(center.x - size * 0.14f, center.y - size * 0.12f), col, 2.0f);
        draw->AddRectFilled(ImVec2(center.x + size * 0.14f, center.y - size * 0.30f), ImVec2(center.x + size * 0.30f, center.y - size * 0.12f), col, 2.0f);
    }

    void DrawIconLocal(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        draw->AddCircleFilled(ImVec2(center.x, center.y - size * 0.18f), size * 0.17f, col);
        ImVec2 body_pts[4] = {
            ImVec2(center.x - size * 0.32f, center.y + size * 0.35f),
            ImVec2(center.x - size * 0.22f, center.y + size * 0.06f),
            ImVec2(center.x + size * 0.22f, center.y + size * 0.06f),
            ImVec2(center.x + size * 0.32f, center.y + size * 0.35f)
        };
        draw->AddConvexPolyFilled(body_pts, 4, col);
    }

    void DrawIconWorld(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        draw->AddCircle(center, size * 0.35f, col, 20, 1.5f);
        draw->AddLine(ImVec2(center.x - size * 0.35f, center.y), ImVec2(center.x + size * 0.35f, center.y), col, 1.5f);
        draw->AddLine(ImVec2(center.x, center.y - size * 0.35f), ImVec2(center.x, center.y + size * 0.35f), col, 1.5f);
        draw->AddEllipse(center, ImVec2(size * 0.18f, size * 0.35f), col, 0.0f, 16, 1.3f);
    }

    void DrawIconExploits(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        if (g_srv_lightning) {
            DrawIconLightning(draw, center, size, col);
            return;
        }
        float y1 = center.y - size * 0.22f;
        float y2 = center.y;
        float y3 = center.y + size * 0.22f;
        float x_min = center.x - size * 0.32f;
        float x_max = center.x + size * 0.32f;

        draw->AddLine(ImVec2(x_min, y1), ImVec2(x_max, y1), col, 1.5f);
        draw->AddRectFilled(ImVec2(center.x - size * 0.16f, y1 - size * 0.08f), ImVec2(center.x - size * 0.06f, y1 + size * 0.08f), col, 1.5f);

        draw->AddLine(ImVec2(x_min, y2), ImVec2(x_max, y2), col, 1.5f);
        draw->AddRectFilled(ImVec2(center.x + size * 0.06f, y2 - size * 0.08f), ImVec2(center.x + size * 0.16f, y2 + size * 0.08f), col, 1.5f);

        draw->AddLine(ImVec2(x_min, y3), ImVec2(x_max, y3), col, 1.5f);
        draw->AddRectFilled(ImVec2(center.x - size * 0.06f, y3 - size * 0.08f), ImVec2(center.x + size * 0.04f, y3 + size * 0.08f), col, 1.5f);
    }

    void DrawIconSettings(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        if (g_srv_settings) {
            ImVec2 p_min(center.x - size * 0.5f, center.y - size * 0.5f);
            ImVec2 p_max(center.x + size * 0.5f, center.y + size * 0.5f);
            draw->AddImage((ImTextureID)g_srv_settings, p_min, p_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), col);
            return;
        }
        draw->AddCircle(center, size * 0.26f, col, 16, 2.0f);
        draw->AddCircleFilled(center, size * 0.11f, col);
        for (int i = 0; i < 6; ++i) {
            float a = i * (3.14159265f / 3.0f);
            float cos_a = cosf(a);
            float sin_a = sinf(a);
            ImVec2 p_a(center.x + cos_a * size * 0.22f, center.y + sin_a * size * 0.22f);
            ImVec2 p_b(center.x + cos_a * size * 0.36f, center.y + sin_a * size * 0.36f);
            draw->AddLine(p_a, p_b, col, 2.4f);
        }
    }

    void DrawIconClose(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        float d = size * 0.22f;
        draw->AddLine(ImVec2(center.x - d, center.y - d), ImVec2(center.x + d, center.y + d), col, 1.5f);
        draw->AddLine(ImVec2(center.x + d, center.y - d), ImVec2(center.x - d, center.y + d), col, 1.5f);
    }

    void DrawIconMouse(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        if (g_srv_mouse) {
            ImVec2 p_min(center.x - size * 0.5f, center.y - size * 0.5f);
            ImVec2 p_max(center.x + size * 0.5f, center.y + size * 0.5f);
            draw->AddImage((ImTextureID)g_srv_mouse, p_min, p_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), col);
            return;
        }
        float w = size * 0.52f;
        float h = size * 0.78f;
        ImVec2 p_min(center.x - w * 0.5f, center.y - h * 0.5f);
        ImVec2 p_max(center.x + w * 0.5f, center.y + h * 0.5f);
        draw->AddRect(p_min, p_max, col, w * 0.5f, 0, 1.4f);

        draw->AddLine(ImVec2(center.x, p_min.y + 2.0f), ImVec2(center.x, center.y - 1.0f), col, 1.2f);

        draw->AddLine(ImVec2(center.x, center.y - 4.0f), ImVec2(center.x, center.y - 1.0f), col, 2.0f);
    }

    void DrawIconEye(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        if (g_srv_eye) {
            ImVec2 p_min(center.x - size * 0.5f, center.y - size * 0.5f);
            ImVec2 p_max(center.x + size * 0.5f, center.y + size * 0.5f);
            draw->AddImage((ImTextureID)g_srv_eye, p_min, p_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), col);
            return;
        }
        float rx = size * 0.44f;
        float ry = size * 0.26f;

        draw->AddBezierQuadratic(ImVec2(center.x - rx, center.y), ImVec2(center.x, center.y - ry * 1.6f), ImVec2(center.x + rx, center.y), col, 1.5f);
        draw->AddBezierQuadratic(ImVec2(center.x - rx, center.y), ImVec2(center.x, center.y + ry * 1.6f), ImVec2(center.x + rx, center.y), col, 1.5f);

        draw->AddCircleFilled(center, size * 0.15f, col, 16);
    }

    void DrawIconLightning(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        if (g_srv_lightning) {
            ImVec2 p_min(center.x - size * 0.5f, center.y - size * 0.5f);
            ImVec2 p_max(center.x + size * 0.5f, center.y + size * 0.5f);
            draw->AddImage((ImTextureID)g_srv_lightning, p_min, p_max, ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f), col);
            return;
        }
        float s = size * 0.5f;
        ImVec2 pts[6] = {
            ImVec2(center.x + s * 0.25f, center.y - s * 0.95f),
            ImVec2(center.x - s * 0.75f, center.y + s * 0.05f),
            ImVec2(center.x - s * 0.05f, center.y + s * 0.05f),
            ImVec2(center.x - s * 0.35f, center.y + s * 0.95f),
            ImVec2(center.x + s * 0.75f, center.y - s * 0.05f),
            ImVec2(center.x + s * 0.05f, center.y - s * 0.05f)
        };
        draw->AddConvexPolyFilled(pts, 6, col);
    }

    void DrawIconShirt(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        float s = size * 0.45f;
        ImVec2 pts[8] = {
            ImVec2(center.x - s * 0.4f, center.y - s * 0.8f),
            ImVec2(center.x - s * 0.9f, center.y - s * 0.4f),
            ImVec2(center.x - s * 0.65f, center.y - s * 0.05f),
            ImVec2(center.x - s * 0.45f, center.y - s * 0.2f),
            ImVec2(center.x - s * 0.45f, center.y + s * 0.85f),
            ImVec2(center.x + s * 0.45f, center.y + s * 0.85f),
            ImVec2(center.x + s * 0.45f, center.y - s * 0.2f),
            ImVec2(center.x + s * 0.65f, center.y - s * 0.05f)
        };
        draw->AddConvexPolyFilled(pts, 8, col);

        draw->AddLine(ImVec2(center.x - s * 0.35f, center.y - s * 0.8f), ImVec2(center.x, center.y - s * 0.45f), IM_COL32(18, 18, 24, 255), 1.5f);
        draw->AddLine(ImVec2(center.x + s * 0.35f, center.y - s * 0.8f), ImVec2(center.x, center.y - s * 0.45f), IM_COL32(18, 18, 24, 255), 1.5f);
    }

    void DrawIconLayers(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        float s = size * 0.48f;

        ImVec2 p_top[4] = {
            ImVec2(center.x, center.y - s * 0.55f),
            ImVec2(center.x + s * 0.8f, center.y - s * 0.2f),
            ImVec2(center.x, center.y + s * 0.15f),
            ImVec2(center.x - s * 0.8f, center.y - s * 0.2f)
        };
        draw->AddPolyline(p_top, 4, col, ImDrawFlags_Closed, 1.4f);

        ImVec2 p_bot[3] = {
            ImVec2(center.x - s * 0.8f, center.y + s * 0.25f),
            ImVec2(center.x, center.y + s * 0.6f),
            ImVec2(center.x + s * 0.8f, center.y + s * 0.25f)
        };
        draw->AddPolyline(p_bot, 3, col, 0, 1.4f);
    }

    void DrawIconChat(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        float w = size * 0.65f;
        float h = size * 0.48f;
        ImVec2 p_min(center.x - w * 0.5f, center.y - h * 0.5f - 1.0f);
        ImVec2 p_max(center.x + w * 0.5f, center.y + h * 0.5f - 1.0f);
        draw->AddRectFilled(p_min, p_max, col, 4.0f);

        ImVec2 tail[3] = {
            ImVec2(center.x - w * 0.3f, p_max.y),
            ImVec2(center.x - w * 0.05f, p_max.y),
            ImVec2(center.x - w * 0.42f, p_max.y + 4.5f)
        };
        draw->AddConvexPolyFilled(tail, 3, col);
    }

    void DrawIconKeyboard(ImDrawList* draw, ImVec2 center, float size, ImU32 col) {
        float w = size * 0.8f;
        float h = size * 0.5f;
        ImVec2 p_min(center.x - w * 0.5f, center.y - h * 0.5f);
        ImVec2 p_max(center.x + w * 0.5f, center.y + h * 0.5f);
        draw->AddRect(p_min, p_max, col, 2.0f, 0, 1.2f);

        draw->AddLine(ImVec2(p_min.x + 3.0f, center.y - 1.5f), ImVec2(p_max.x - 3.0f, center.y - 1.5f), col, 1.0f);
        draw->AddLine(ImVec2(p_min.x + 4.0f, center.y + 2.5f), ImVec2(p_max.x - 4.0f, center.y + 2.5f), col, 1.0f);
    }

    void DrawLogoXRC(ImDrawList* draw, ImVec2 pos, float scale) {

        ImU32 whiteCol = IM_COL32(255, 255, 255, 255);
        ImU32 redCol   = IM_COL32(235, 15, 55, 255);
        ImU32 glowCol  = IM_COL32(235, 15, 55, 45);

        float x = pos.x;
        float y = pos.y;

        draw->AddCircleFilled(ImVec2(x + 55.0f * scale, y + 14.0f * scale), 20.0f * scale, glowCol, 24);

        draw->AddLine(ImVec2(x + 4.0f * scale, y + 2.0f * scale), ImVec2(x + 22.0f * scale, y + 24.0f * scale), whiteCol, 4.0f * scale);
        draw->AddLine(ImVec2(x + 22.0f * scale, y + 2.0f * scale), ImVec2(x + 4.0f * scale, y + 24.0f * scale), whiteCol, 4.0f * scale);

        draw->AddLine(ImVec2(x + 30.0f * scale, y + 2.0f * scale), ImVec2(x + 30.0f * scale, y + 24.0f * scale), whiteCol, 3.8f * scale);
        draw->AddLine(ImVec2(x + 30.0f * scale, y + 2.0f * scale), ImVec2(x + 42.0f * scale, y + 2.0f * scale), whiteCol, 3.8f * scale);
        draw->AddLine(ImVec2(x + 42.0f * scale, y + 2.0f * scale), ImVec2(x + 42.0f * scale, y + 13.0f * scale), whiteCol, 3.8f * scale);
        draw->AddLine(ImVec2(x + 30.0f * scale, y + 13.0f * scale), ImVec2(x + 42.0f * scale, y + 13.0f * scale), whiteCol, 3.8f * scale);
        draw->AddLine(ImVec2(x + 35.0f * scale, y + 13.0f * scale), ImVec2(x + 44.0f * scale, y + 24.0f * scale), whiteCol, 3.8f * scale);

        draw->AddLine(ImVec2(x + 65.0f * scale, y + 2.0f * scale), ImVec2(x + 52.0f * scale, y + 2.0f * scale), redCol, 4.2f * scale);
        draw->AddLine(ImVec2(x + 52.0f * scale, y + 2.0f * scale), ImVec2(x + 52.0f * scale, y + 24.0f * scale), redCol, 4.2f * scale);
        draw->AddLine(ImVec2(x + 52.0f * scale, y + 24.0f * scale), ImVec2(x + 65.0f * scale, y + 24.0f * scale), redCol, 4.2f * scale);

        ImVec2 r_head(x + 72.0f * scale, y + 6.0f * scale);
        draw->AddCircleFilled(r_head, 2.5f * scale, redCol, 12);
        draw->AddLine(r_head, ImVec2(x + 75.0f * scale, y + 15.0f * scale), redCol, 2.0f * scale);
        draw->AddLine(ImVec2(x + 75.0f * scale, y + 15.0f * scale), ImVec2(x + 82.0f * scale, y + 24.0f * scale), redCol, 2.0f * scale);
        draw->AddLine(ImVec2(x + 75.0f * scale, y + 15.0f * scale), ImVec2(x + 69.0f * scale, y + 22.0f * scale), redCol, 2.0f * scale);
    }
}
