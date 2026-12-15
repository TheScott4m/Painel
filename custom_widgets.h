#pragma once

#include <imgui.h>
#include <imgui_internal.h>

namespace Widgets {
    bool CustomSidebarTab(const char* id, int icon_type, const char* label, bool active, float dt);
    bool CustomSubTab(const char* id, const char* label, bool active, float dt);
    bool SubTabBar(const char* id, int* current_subtab, const char* const subtabs[], int count, ImVec2 pos, float dt);
    void DrawCapsuleGradientH(ImDrawList* draw, ImVec2 min, ImVec2 max, ImU32 col_left, ImU32 col_right);
    void SectionHeader(const char* title);
    bool CustomCheckbox(const char* label, bool* v, float dt);
    bool CustomSliderInt(const char* label, int* v, int v_min, int v_max, const char* format, float dt);
    bool CustomSliderFloat(const char* label, float* v, float v_min, float v_max, const char* format, float dt);
    bool CustomKeybind(const char* label, int* key, float dt);
    bool CustomCombo(const char* label, int* current_item, const char* const items[], int items_count, float dt);
    bool CustomButton(const char* label, ImVec2 size, float dt);
    bool CustomColorEdit(const char* label, ImU32* color, float dt);
    bool CustomColorSquare(const char* label, ImU32* color, float dt);

    bool BeginCard(const char* title, ImVec2 size, float dt = 0.016f);
    bool BeginCard(const char* title, ImVec2 size, float* scroll_target, float* scroll_current, float dt);
    void EndCard();
    void EndCard(float* scroll_target, float* scroll_current, float dt);

    bool BeginSmoothChild(const char* id, ImVec2 size, float* scroll_target, float* scroll_current, float dt);
    void EndSmoothChild(float* scroll_target, float* scroll_current, float dt);

    void RenderActivePopups(float dt);
    bool IsMouseOverActiveCombo();
    bool IsActiveComboOpen();
    ImRect GetActiveComboRect();

    ImU32 LerpColor(ImU32 col_a, ImU32 col_b, float t);
    float LerpFloat(float a, float b, float t);
}
