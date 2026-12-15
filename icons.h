#pragma once

#include <d3d11.h>
#include <imgui.h>

namespace Icons {
    void Initialize(ID3D11Device* device);
    void Shutdown();

    void DrawLogoXRC(ImDrawList* draw, ImVec2 pos, float scale = 1.0f);
    void DrawIconMouse(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconEye(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconLightning(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconShirt(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconLayers(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconChat(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconKeyboard(ImDrawList* draw, ImVec2 center, float size, ImU32 col);

    void DrawLogoV(ImDrawList* draw, ImVec2 center, float size);
    void DrawIconCombat(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconVisuals(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconLocal(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconWorld(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconExploits(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconSettings(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
    void DrawIconClose(ImDrawList* draw, ImVec2 center, float size, ImU32 col);
}
