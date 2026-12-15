#include "custom_widgets.h"
#include "icons.h"
#include "menu.h"
#include "i18n.h"
#include <imgui_internal.h>
#include <cmath>
#include <unordered_map>
#include <string>

namespace Widgets {

    struct SidebarTabAnim {
        float active_t = 0.0f;
        float hover_t = 0.0f;
    };

    struct SubTabAnim {
        float active_t = 0.0f;
        float hover_t = 0.0f;
    };

    struct CheckboxAnim {
        float check_t = 0.0f;
        float hover_t = 0.0f;
    };

    struct SliderAnim {
        float current_frac = 0.0f;
        float hover_t = 0.0f;
        float active_t = 0.0f;
    };

    struct KeybindAnim {
        float hover_t = 0.0f;
        float active_t = 0.0f;
    };

    struct ComboAnim {
        float open_t = 0.0f;
        float hover_t = 0.0f;
    };

    struct ButtonAnim {
        float hover_t = 0.0f;
        float click_t = 0.0f;
    };

    struct ActiveComboPopup {
        ImGuiID id = 0;
        ImRect box_bb = ImRect(0, 0, 0, 0);
        ImRect pop_bb = ImRect(0, 0, 0, 0);
        int* current_item = nullptr;
        const char* items[16] = {};
        int items_count = 0;
        float open_t = 0.0f;
        ImFont* font = nullptr;
    };

    struct SubTabBarAnim {
        float indicator_min_x = 0.0f;
        float indicator_max_x = 0.0f;
        bool initialized = false;
    };

    static std::unordered_map<ImGuiID, SidebarTabAnim> g_sidebar_tab_anims;
    static std::unordered_map<ImGuiID, SubTabAnim> g_subtab_anims;
    static std::unordered_map<ImGuiID, SubTabBarAnim> g_subtab_bar_anims;
    static std::unordered_map<ImGuiID, float> g_subtab_hover_anims;
    static std::unordered_map<ImGuiID, CheckboxAnim> g_checkbox_anims;
    static std::unordered_map<ImGuiID, SliderAnim> g_slider_anims;
    static std::unordered_map<ImGuiID, KeybindAnim> g_keybind_anims;
    static std::unordered_map<ImGuiID, ComboAnim> g_combo_anims;
    static std::unordered_map<ImGuiID, ButtonAnim> g_button_anims;

    static ImGuiID g_active_keybind_id = 0;
    static ImGuiID g_active_combo_id = 0;
    static ActiveComboPopup g_active_popup;
    static ImGuiID g_combo_changed_id = 0;
    static int g_combo_changed_val = -1;

    bool IsMouseOverActiveCombo() {
        if (g_active_combo_id == 0 && g_active_popup.id == 0) return false;
        if (g_active_popup.open_t <= 0.05f) return false;
        return ImGui::IsMouseHoveringRect(g_active_popup.pop_bb.Min, g_active_popup.pop_bb.Max, false);
    }

    bool IsActiveComboOpen() {
        return (g_active_combo_id != 0 || g_active_popup.id != 0) && (g_active_popup.open_t > 0.05f);
    }

    ImRect GetActiveComboRect() {
        return g_active_popup.pop_bb;
    }

    ImU32 LerpColor(ImU32 col_a, ImU32 col_b, float t) {
        if (t <= 0.0f) return col_a;
        if (t >= 1.0f) return col_b;
        int r_a = (col_a >> 0) & 0xFF;
        int g_a = (col_a >> 8) & 0xFF;
        int b_a = (col_a >> 16) & 0xFF;
        int a_a = (col_a >> 24) & 0xFF;

        int r_b = (col_b >> 0) & 0xFF;
        int g_b = (col_b >> 8) & 0xFF;
        int b_b = (col_b >> 16) & 0xFF;
        int a_b = (col_b >> 24) & 0xFF;

        int r = (int)(r_a + (r_b - r_a) * t);
        int g = (int)(g_a + (g_b - g_a) * t);
        int b = (int)(b_a + (b_b - b_a) * t);
        int a = (int)(a_a + (a_b - a_a) * t);

        return IM_COL32(r, g, b, a);
    }

    float LerpFloat(float a, float b, float t) {
        return a + (b - a) * t;
    }

    void SectionHeader(const char* title) {
        ImDrawList* draw = ImGui::GetWindowDrawList();
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImFont* font = Menu::Get().font_sub;
        if (font) ImGui::PushFont(font);

        float avail_w = ImGui::GetContentRegionAvail().x;

        draw->AddRectFilled(ImVec2(pos.x, pos.y + 1.0f), ImVec2(pos.x + 3.5f, pos.y + 16.0f), IM_COL32(229, 9, 20, 255), 1.5f);

        draw->AddText(ImVec2(pos.x + 9.0f, pos.y), IM_COL32(225, 225, 232, 255), title);
        ImVec2 sz = ImGui::CalcTextSize(title);

        if (font) ImGui::PopFont();
        ImGui::Dummy(ImVec2(0.0f, sz.y + 7.0f));
    }

    void DrawCapsuleGradientH(ImDrawList* draw, ImVec2 min, ImVec2 max, ImU32 col_left, ImU32 col_right) {
        float h = max.y - min.y;
        float r = h * 0.5f;
        float cy = (min.y + max.y) * 0.5f;
        float w = max.x - min.x;
        if (w <= 0.0f || h <= 0.0f) return;

        const int steps = 40;
        draw->PrimReserve(steps * 6, (steps + 1) * 2);

        ImDrawIdx idx = (ImDrawIdx)draw->_VtxCurrentIdx;
        for (int i = 0; i <= steps; ++i) {
            float t = (float)i / (float)steps;
            float x = min.x + w * t;
            float dy = r;
            if (x < min.x + r) {
                float dx = (min.x + r) - x;
                dy = sqrtf(ImMax(0.0f, r * r - dx * dx));
            } else if (x > max.x - r) {
                float dx = x - (max.x - r);
                dy = sqrtf(ImMax(0.0f, r * r - dx * dx));
            }

            ImU32 col = LerpColor(col_left, col_right, t);
            draw->PrimWriteVtx(ImVec2(x, cy - dy), ImVec2(0.0f, 0.0f), col);
            draw->PrimWriteVtx(ImVec2(x, cy + dy), ImVec2(0.0f, 0.0f), col);
        }

        for (int i = 0; i < steps; ++i) {
            ImDrawIdx i0 = idx + (ImDrawIdx)(i * 2);
            ImDrawIdx i1 = i0 + 1;
            ImDrawIdx i2 = i0 + 2;
            ImDrawIdx i3 = i0 + 3;

            draw->PrimWriteIdx(i0);
            draw->PrimWriteIdx(i1);
            draw->PrimWriteIdx(i2);

            draw->PrimWriteIdx(i2);
            draw->PrimWriteIdx(i1);
            draw->PrimWriteIdx(i3);
        }
    }

    bool CustomSidebarTab(const char* id, int icon_type, const char* label, bool active, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(id);
        SidebarTabAnim& anim = g_sidebar_tab_anims[item_id];

        float target_active = active ? 1.0f : 0.0f;
        anim.active_t += (target_active - anim.active_t) * (1.0f - expf(-18.0f * dt));

        ImVec2 pos = ImGui::GetCursorScreenPos();
        float width = 130.0f;
        float height = 30.0f;
        ImRect bb(pos, ImVec2(pos.x + width, pos.y + height));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        bool hovered = false, held = false;
        bool pressed = false;
        if (!IsMouseOverActiveCombo()) {
            pressed = ImGui::ButtonBehavior(bb, item_id, &hovered, &held);
        }

        float target_hover = hovered ? 1.0f : 0.0f;
        anim.hover_t += (target_hover - anim.hover_t) * (1.0f - expf(-18.0f * dt));

        ImDrawList* draw = window->DrawList;

        if (anim.active_t > 0.01f) {
            draw->AddRectFilled(bb.Min, bb.Max, IM_COL32(229, 9, 20, (int)(255 * anim.active_t)), 7.0f);
        } else if (anim.hover_t > 0.01f) {
            draw->AddRectFilled(bb.Min, bb.Max, IM_COL32(28, 28, 36, (int)(180 * anim.hover_t)), 7.0f);
        }

        ImU32 col_text_inactive = LerpColor(IM_COL32(130, 130, 140, 255), IM_COL32(220, 220, 230, 255), anim.hover_t);
        ImU32 col_text_active = IM_COL32(255, 255, 255, 255);
        ImU32 col_text = LerpColor(col_text_inactive, col_text_active, anim.active_t);

        ImFont* font = Menu::Get().font_bold ? Menu::Get().font_bold : Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        ImVec2 text_sz = ImGui::CalcTextSize(label);
        ImVec2 text_pos(bb.Min.x + 16.0f, bb.Min.y + (height - text_sz.y) * 0.5f);
        draw->AddText(text_pos, col_text, label);
        if (font) ImGui::PopFont();

        return pressed;
    }

    bool CustomSubTab(const char* id, const char* label, bool active, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(id);
        SubTabAnim& anim = g_subtab_anims[item_id];

        float target_active = active ? 1.0f : 0.0f;
        anim.active_t += (target_active - anim.active_t) * (1.0f - expf(-18.0f * dt));

        ImFont* font = Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        ImVec2 text_sz = ImGui::CalcTextSize(label);
        if (font) ImGui::PopFont();

        float width = text_sz.x + 24.0f;
        float height = 28.0f;
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImRect bb(pos, ImVec2(pos.x + width, pos.y + height));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        bool hovered = false, held = false;
        bool pressed = false;
        if (!IsMouseOverActiveCombo()) {
            pressed = ImGui::ButtonBehavior(bb, item_id, &hovered, &held);
        }

        float target_hover = hovered ? 1.0f : 0.0f;
        anim.hover_t += (target_hover - anim.hover_t) * (1.0f - expf(-18.0f * dt));

        ImDrawList* draw = window->DrawList;

        ImU32 col_bg_inactive = IM_COL32(0, 0, 0, 0);
        ImU32 col_bg_active = IM_COL32(36, 4, 8, 255);
        ImU32 col_bg = LerpColor(col_bg_inactive, col_bg_active, anim.active_t);

        ImU32 col_border_inactive = IM_COL32(0, 0, 0, 0);
        ImU32 col_border_active = IM_COL32(85, 10, 18, 255);
        ImU32 col_border = LerpColor(col_border_inactive, col_border_active, anim.active_t);

        if (anim.active_t > 0.01f) {
            draw->AddRectFilled(bb.Min, bb.Max, col_bg, 6.5f);
            draw->AddRect(bb.Min, bb.Max, col_border, 6.5f, 0, 1.0f);
            draw->AddRect(ImVec2(bb.Min.x - 1.0f, bb.Min.y - 1.0f), ImVec2(bb.Max.x + 1.0f, bb.Max.y + 1.0f), IM_COL32(229, 9, 20, (int)(25.0f * anim.active_t)), 7.5f, 0, 1.0f);
            draw->AddLine(ImVec2(bb.Min.x + 5.0f, bb.Min.y + 1.0f), ImVec2(bb.Max.x - 5.0f, bb.Min.y + 1.0f), IM_COL32(255, 60, 80, (int)(50.0f * anim.active_t)), 1.0f);
        } else if (anim.hover_t > 0.01f) {
            draw->AddRectFilled(bb.Min, bb.Max, IM_COL32(22, 22, 26, (int)(110 * anim.hover_t)), 6.0f);
        }

        ImU32 col_text_inactive = LerpColor(IM_COL32(110, 110, 118, 255), IM_COL32(195, 195, 202, 255), anim.hover_t);
        ImU32 col_text_active = IM_COL32(235, 15, 30, 255);
        ImU32 col_text = LerpColor(col_text_inactive, col_text_active, anim.active_t);

        if (font) ImGui::PushFont(font);
        ImVec2 text_pos(bb.Min.x + (width - text_sz.x) * 0.5f, bb.Min.y + (height - text_sz.y) * 0.5f);
        draw->AddText(text_pos, col_text, label);
        if (font) ImGui::PopFont();

        return pressed;
    }

    bool SubTabBar(const char* id, int* current_subtab, const char* const subtabs[], int count, ImVec2 pos, float dt) {
        if (!current_subtab || !subtabs || count <= 0) return false;

        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID bar_id = window->GetID(id);
        SubTabBarAnim& bar_anim = g_subtab_bar_anims[bar_id];

        ImDrawList* draw = window->DrawList;
        ImFont* font = Menu::Get().font_regular;

        float cur_x = pos.x;
        float tab_h = 28.0f;
        float spacing = 8.0f;

        float target_min_x = 0.0f;
        float target_max_x = 0.0f;
        bool value_changed = false;

        struct TabItemData {
            ImRect bb;
            bool hovered;
            bool pressed;
            float hover_t;
        };
        TabItemData items[8];

        for (int i = 0; i < count && i < 8; ++i) {
            ImVec2 text_sz(0, 0);
            if (font) ImGui::PushFont(font);
            text_sz = ImGui::CalcTextSize(subtabs[i]);
            if (font) ImGui::PopFont();

            float tab_w = text_sz.x + 24.0f;
            ImRect bb(ImVec2(cur_x, pos.y), ImVec2(cur_x + tab_w, pos.y + tab_h));
            items[i].bb = bb;

            ImGuiID item_id = window->GetID(subtabs[i]);
            ImGui::ItemSize(bb);
            if (!ImGui::ItemAdd(bb, item_id)) continue;

            bool hovered = false, held = false;
            bool pressed = false;
            if (!IsMouseOverActiveCombo()) {
                pressed = ImGui::ButtonBehavior(bb, item_id, &hovered, &held);
            }

            if (pressed && *current_subtab != i) {
                *current_subtab = i;
                value_changed = true;
            }

            items[i].hovered = hovered;
            items[i].pressed = pressed;

            float& h_t = g_subtab_hover_anims[item_id];
            float target_h = hovered ? 1.0f : 0.0f;
            h_t += (target_h - h_t) * (1.0f - expf(-18.0f * dt));
            items[i].hover_t = h_t;

            if (i == *current_subtab) {
                target_min_x = bb.Min.x;
                target_max_x = bb.Max.x;
            }

            cur_x += tab_w + spacing;
        }

        if (!bar_anim.initialized) {
            bar_anim.indicator_min_x = target_min_x;
            bar_anim.indicator_max_x = target_max_x;
            bar_anim.initialized = true;
        } else {
            float speed = 1.0f - expf(-18.0f * dt);
            bar_anim.indicator_min_x += (target_min_x - bar_anim.indicator_min_x) * speed;
            bar_anim.indicator_max_x += (target_max_x - bar_anim.indicator_max_x) * speed;
        }

        if (count > 1) {
            float total_w = (cur_x - spacing) - pos.x;
            draw->AddRectFilled(ImVec2(pos.x - 3.0f, pos.y - 2.0f), ImVec2(pos.x + total_w + 3.0f, pos.y + tab_h + 2.0f), IM_COL32(14, 14, 18, 255), 7.0f);
            draw->AddRect(ImVec2(pos.x - 3.0f, pos.y - 2.0f), ImVec2(pos.x + total_w + 3.0f, pos.y + tab_h + 2.0f), IM_COL32(28, 28, 36, 255), 7.0f, 0, 1.0f);
        }

        for (int i = 0; i < count && i < 8; ++i) {
            if (i != *current_subtab && items[i].hover_t > 0.01f) {
                draw->AddRectFilled(items[i].bb.Min, items[i].bb.Max, IM_COL32(26, 26, 32, (int)(110 * items[i].hover_t)), 6.0f);
            }
        }

        ImVec2 ind_min(bar_anim.indicator_min_x, pos.y);
        ImVec2 ind_max(bar_anim.indicator_max_x, pos.y + tab_h);
        draw->AddRectFilled(ind_min, ind_max, IM_COL32(229, 9, 20, 255), 6.0f);

        for (int i = 0; i < count && i < 8; ++i) {
            ImU32 col_text;
            if (i == *current_subtab) {
                col_text = IM_COL32(255, 255, 255, 255);
            } else {
                col_text = LerpColor(IM_COL32(130, 130, 140, 255), IM_COL32(210, 210, 220, 255), items[i].hover_t);
            }

            ImFont* font = Menu::Get().font_bold ? Menu::Get().font_bold : Menu::Get().font_regular;
            if (font) ImGui::PushFont(font);
            ImVec2 text_sz = ImGui::CalcTextSize(subtabs[i]);
            float offset_x = (items[i].bb.GetWidth() - text_sz.x) * 0.5f;
            if (offset_x < 0.0f) offset_x = 0.0f;
            ImVec2 text_pos(items[i].bb.Min.x + offset_x, items[i].bb.Min.y + (tab_h - text_sz.y) * 0.5f);
            draw->AddText(text_pos, col_text, subtabs[i]);
            if (font) ImGui::PopFont();
        }

        return value_changed;
    }

    bool CustomCheckbox(const char* label, bool* v, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(label);
        CheckboxAnim& anim = g_checkbox_anims[item_id];

        float target_check = *v ? 1.0f : 0.0f;
        anim.check_t += (target_check - anim.check_t) * (1.0f - expf(-24.0f * dt));

        ImVec2 pos = ImGui::GetCursorScreenPos();
        float avail_w = ImGui::GetContentRegionAvail().x;
        float height = 34.0f;
        ImRect bb(pos, ImVec2(pos.x + avail_w, pos.y + height));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        bool hovered = false, held = false;
        bool pressed = false;
        if (!IsMouseOverActiveCombo()) {
            pressed = ImGui::ButtonBehavior(bb, item_id, &hovered, &held);
            if (pressed) {
                *v = !(*v);
            }
        }

        float target_hover = hovered ? 1.0f : 0.0f;
        anim.hover_t += (target_hover - anim.hover_t) * (1.0f - expf(-20.0f * dt));

        ImDrawList* draw = window->DrawList;

        if (anim.hover_t > 0.01f) {
            draw->AddRectFilled(bb.Min, bb.Max, IM_COL32(255, 255, 255, (int)(10 * anim.hover_t)), 4.0f);
        }

        float box_sz = 21.0f;
        float box_x = bb.Max.x - box_sz - 6.0f;
        float box_y = bb.Min.y + (height - box_sz) * 0.5f;
        ImRect box_bb(ImVec2(box_x, box_y), ImVec2(box_x + box_sz, box_y + box_sz));

        ImU32 col_box_bg_unchecked = LerpColor(IM_COL32(18, 18, 24, 255), IM_COL32(26, 26, 34, 255), anim.hover_t);
        ImU32 col_box_bg_checked = IM_COL32(229, 9, 20, 255);
        ImU32 col_box_bg = LerpColor(col_box_bg_unchecked, col_box_bg_checked, anim.check_t);

        ImU32 col_box_border_unchecked = LerpColor(IM_COL32(36, 36, 46, 255), IM_COL32(65, 65, 80, 255), anim.hover_t);
        ImU32 col_box_border_checked = IM_COL32(229, 9, 20, 255);
        ImU32 col_box_border = LerpColor(col_box_border_unchecked, col_box_border_checked, anim.check_t);

        draw->AddRectFilled(box_bb.Min, box_bb.Max, col_box_bg, 4.0f);
        draw->AddRect(box_bb.Min, box_bb.Max, col_box_border, 4.0f, 0, 1.2f);

        if (anim.check_t > 0.02f) {
            float alpha = anim.check_t;
            ImU32 check_col = IM_COL32(255, 255, 255, (int)(255 * alpha));
            ImVec2 p1(box_bb.Min.x + 4.2f, box_bb.Min.y + 10.5f);
            ImVec2 p2(box_bb.Min.x + 8.2f, box_bb.Min.y + 15.0f);
            ImVec2 p3(box_bb.Min.x + 16.5f, box_bb.Min.y + 6.0f);
            draw->AddLine(p1, p2, check_col, 2.2f);
            draw->AddLine(p2, p3, check_col, 2.2f);
        }

        ImU32 col_text = LerpColor(IM_COL32(190, 190, 200, 255), IM_COL32(255, 255, 255, 255), ImMax(anim.check_t * 0.5f, anim.hover_t));
        ImFont* font = Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        ImVec2 text_sz = ImGui::CalcTextSize(label);
        ImVec2 text_pos(bb.Min.x + 8.0f, bb.Min.y + (height - text_sz.y) * 0.5f);
        draw->AddText(text_pos, col_text, label);
        if (font) ImGui::PopFont();

        return pressed;
    }

    bool CustomSliderInt(const char* label, int* v, int v_min, int v_max, const char* format, float dt) {
        float f_val = (float)(*v);
        bool modified = CustomSliderFloat(label, &f_val, (float)v_min, (float)v_max, format, dt);
        if (modified) {
            *v = (int)roundf(f_val);
        }
        return modified;
    }

    bool CustomSliderFloat(const char* label, float* v, float v_min, float v_max, const char* format, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(label);
        SliderAnim& anim = g_slider_anims[item_id];

        float width = ImGui::GetContentRegionAvail().x;
        float height = 42.0f;
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImRect bb(pos, ImVec2(pos.x + width, pos.y + height));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        ImRect track_bb(ImVec2(bb.Min.x + 4.0f, bb.Min.y + 26.0f), ImVec2(bb.Max.x - 4.0f, bb.Min.y + 33.0f));

        bool hovered = !IsMouseOverActiveCombo() && ImGui::IsMouseHoveringRect(bb.Min, bb.Max);
        bool clicked = hovered && ImGui::IsMouseClicked(0);

        if (clicked) {
            ImGui::SetActiveID(item_id, window);
            ImGui::SetFocusID(item_id, window);
        }

        bool active = (ImGui::GetActiveID() == item_id);
        if (active) {
            if (ImGui::IsMouseDown(0)) {
                float mouse_x = ImGui::GetIO().MousePos.x;
                float norm = (mouse_x - track_bb.Min.x) / (track_bb.GetWidth());
                if (norm < 0.0f) norm = 0.0f;
                if (norm > 1.0f) norm = 1.0f;
                *v = v_min + norm * (v_max - v_min);
            } else {
                ImGui::ClearActiveID();
            }
        }

        float target_frac = (*v - v_min) / (v_max - v_min);
        if (target_frac < 0.0f) target_frac = 0.0f;
        if (target_frac > 1.0f) target_frac = 1.0f;

        if (anim.current_frac == 0.0f && target_frac > 0.0f) {
            anim.current_frac = target_frac;
        } else {
            anim.current_frac += (target_frac - anim.current_frac) * (1.0f - expf(-24.0f * dt));
        }

        float target_hover = hovered ? 1.0f : 0.0f;
        anim.hover_t += (target_hover - anim.hover_t) * (1.0f - expf(-20.0f * dt));

        ImDrawList* draw = window->DrawList;

        ImU32 col_label = LerpColor(IM_COL32(190, 190, 200, 255), IM_COL32(245, 245, 252, 255), anim.hover_t);
        ImFont* font = Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        draw->AddText(ImVec2(bb.Min.x + 6.0f, bb.Min.y + 1.0f), col_label, label);

        char val_buf[64];
        if (strstr(format, "%d") || strstr(format, "%i")) {
            snprintf(val_buf, sizeof(val_buf), format, (int)roundf(*v));
        } else {
            snprintf(val_buf, sizeof(val_buf), format, *v);
        }

        ImFont* font_val = Menu::Get().font_small ? Menu::Get().font_small : font;
        ImVec2 val_sz = font_val ? font_val->CalcTextSizeA(font_val->FontSize, FLT_MAX, 0.0f, val_buf) : ImGui::CalcTextSize(val_buf);

        ImVec2 val_pos(bb.Max.x - val_sz.x - 6.0f, bb.Min.y + 1.0f);
        draw->AddText(font_val, font_val ? font_val->FontSize : 11.5f, val_pos, IM_COL32(210, 210, 220, 255), val_buf);
        if (font) ImGui::PopFont();

        draw->AddRectFilled(track_bb.Min, track_bb.Max, IM_COL32(20, 20, 26, 255), 4.0f);
        draw->AddRect(track_bb.Min, track_bb.Max, IM_COL32(36, 36, 46, 255), 4.0f, 0, 1.0f);

        float fill_w = track_bb.GetWidth() * anim.current_frac;
        if (fill_w < 4.0f) fill_w = 4.0f;
        if (fill_w > track_bb.GetWidth()) fill_w = track_bb.GetWidth();

        ImRect fill_bb(track_bb.Min, ImVec2(track_bb.Min.x + fill_w, track_bb.Max.y));
        draw->AddRectFilled(fill_bb.Min, fill_bb.Max, IM_COL32(229, 9, 20, 255), 4.0f);

        float thumb_x = track_bb.Min.x + fill_w;
        float thumb_y = (track_bb.Min.y + track_bb.Max.y) * 0.5f;

        draw->AddRectFilled(ImVec2(thumb_x - 3.0f, thumb_y - 6.0f), ImVec2(thumb_x + 3.0f, thumb_y + 6.0f), IM_COL32(255, 255, 255, 255), 3.0f);

        return active;
    }

    bool CustomKeybind(const char* label, int* key, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(label);
        KeybindAnim& anim = g_keybind_anims[item_id];

        float width = ImGui::GetContentRegionAvail().x;
        float height = 28.0f;
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImRect bb(pos, ImVec2(pos.x + width, pos.y + height));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        float btn_w = 100.0f;
        float btn_h = 22.0f;
        ImRect btn_bb(ImVec2(bb.Max.x - btn_w - 6.0f, bb.Min.y + (height - btn_h) * 0.5f), ImVec2(bb.Max.x - 6.0f, bb.Min.y + (height - btn_h) * 0.5f + btn_h));

        bool hovered = !IsMouseOverActiveCombo() && ImGui::IsMouseHoveringRect(btn_bb.Min, btn_bb.Max);
        bool clicked = hovered && ImGui::IsMouseClicked(0);

        if (clicked) {
            if (g_active_keybind_id == item_id) {
                g_active_keybind_id = 0;
            } else {
                g_active_keybind_id = item_id;
            }
        }

        bool listening = (g_active_keybind_id == item_id);
        if (listening) {
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || (GetAsyncKeyState(VK_ESCAPE) & 0x8000)) {
                *key = 0;
                g_active_keybind_id = 0;
            } else if (ImGui::IsMouseClicked(0) && !clicked) {
                *key = VK_LBUTTON;
                g_active_keybind_id = 0;
            } else if (ImGui::IsMouseClicked(1)) {
                *key = VK_RBUTTON;
                g_active_keybind_id = 0;
            } else if (ImGui::IsMouseClicked(2)) {
                *key = VK_MBUTTON;
                g_active_keybind_id = 0;
            } else {
                for (int k = 1; k < 256; ++k) {
                    if (k == VK_ESCAPE) continue;
                    if (k == VK_LBUTTON || k == VK_RBUTTON || k == VK_MBUTTON) continue;
                    if (GetAsyncKeyState(k) & 0x8000) {
                        *key = k;
                        g_active_keybind_id = 0;
                        break;
                    }
                }
            }
        }

        float target_hover = hovered ? 1.0f : 0.0f;
        anim.hover_t += (target_hover - anim.hover_t) * (1.0f - expf(-20.0f * dt));

        float target_active = listening ? 1.0f : 0.0f;
        anim.active_t += (target_active - anim.active_t) * (1.0f - expf(-20.0f * dt));

        ImDrawList* draw = window->DrawList;

        ImFont* font = Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        ImVec2 label_sz = ImGui::CalcTextSize(label);
        ImVec2 label_pos(bb.Min.x + 6.0f, bb.Min.y + (height - label_sz.y) * 0.5f);
        draw->AddText(label_pos, IM_COL32(190, 190, 200, 255), label);

        ImU32 col_btn_bg = listening ? IM_COL32(36, 6, 12, 255) : LerpColor(IM_COL32(20, 20, 26, 255), IM_COL32(28, 28, 36, 255), anim.hover_t);
        ImU32 col_btn_border_norm = LerpColor(IM_COL32(36, 36, 46, 255), IM_COL32(65, 65, 80, 255), anim.hover_t);
        ImU32 col_btn_border_active = IM_COL32(229, 9, 20, 255);
        ImU32 col_btn_border = listening ? col_btn_border_active : col_btn_border_norm;

        draw->AddRectFilled(btn_bb.Min, btn_bb.Max, col_btn_bg, 5.0f);
        draw->AddRect(btn_bb.Min, btn_bb.Max, col_btn_border, 5.0f, 0, 1.0f);

        const char* key_name = i18n::T(i18n::Key::KeyNone);
        char custom_key_buf[32];
        if (listening) {
            key_name = "...";
        } else if (*key > 0) {
            if (*key == VK_LBUTTON) key_name = i18n::T(i18n::Key::KeyLeftBtn);
            else if (*key == VK_RBUTTON) key_name = i18n::T(i18n::Key::KeyRightBtn);
            else if (*key == VK_MBUTTON) key_name = i18n::T(i18n::Key::KeyMiddleBtn);
            else if (*key == VK_XBUTTON1) key_name = "Mouse 4";
            else if (*key == VK_XBUTTON2) key_name = "Mouse 5";
            else if (*key == VK_SHIFT || *key == VK_LSHIFT || *key == VK_RSHIFT) key_name = "Shift";
            else if (*key == VK_CONTROL || *key == VK_LCONTROL || *key == VK_RCONTROL) key_name = "Ctrl";
            else if (*key == VK_MENU) key_name = "Alt";
            else if (*key == VK_SPACE) key_name = i18n::T(i18n::Key::KeySpace);
            else if (*key >= 'A' && *key <= 'Z') {
                custom_key_buf[0] = (char)*key;
                custom_key_buf[1] = '\0';
                key_name = custom_key_buf;
            } else {
                snprintf(custom_key_buf, sizeof(custom_key_buf), i18n::T(i18n::Key::KeyFmt), *key);
                key_name = custom_key_buf;
            }
        }

        ImFont* font_small = Menu::Get().font_small ? Menu::Get().font_small : font;
        ImVec2 key_sz = font_small ? font_small->CalcTextSizeA(font_small->FontSize, FLT_MAX, 0.0f, key_name) : ImGui::CalcTextSize(key_name);
        ImVec2 key_pos(btn_bb.Min.x + 8.0f, btn_bb.Min.y + (btn_h - key_sz.y) * 0.5f);
        draw->AddText(font_small, font_small ? font_small->FontSize : 11.5f, key_pos, listening ? IM_COL32(229, 9, 20, 255) : IM_COL32(220, 220, 230, 255), key_name);

        Icons::DrawIconKeyboard(draw, ImVec2(btn_bb.Max.x - 11.0f, btn_bb.Min.y + btn_h * 0.5f), 10.0f, listening ? IM_COL32(229, 9, 20, 255) : IM_COL32(180, 180, 190, 255));

        if (font) ImGui::PopFont();

        return clicked;
    }

    bool CustomCombo(const char* label, int* current_item, const char* const items[], int items_count, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(label);
        ComboAnim& anim = g_combo_anims[item_id];

        bool value_changed = false;
        if (g_combo_changed_id == item_id) {
            if (current_item) {
                *current_item = g_combo_changed_val;
            }
            value_changed = true;
            g_combo_changed_id = 0;
            g_combo_changed_val = -1;
        }

        float width = ImGui::GetContentRegionAvail().x;
        float height = 34.0f;
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImRect bb(pos, ImVec2(pos.x + width, pos.y + height));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        const char* preview_str = (*current_item >= 0 && *current_item < items_count) ? items[*current_item] : "Select";
        ImFont* font = Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        ImVec2 val_sz = ImGui::CalcTextSize(preview_str);
        if (font) ImGui::PopFont();

        float box_w = ImMax(val_sz.x + 30.0f, 75.0f);
        float box_h = 26.0f;
        ImRect box_bb(ImVec2(bb.Max.x - box_w - 6.0f, bb.Min.y + (height - box_h) * 0.5f), ImVec2(bb.Max.x - 6.0f, bb.Min.y + (height - box_h) * 0.5f + box_h));

        bool hovered = !IsMouseOverActiveCombo() && ImGui::IsMouseHoveringRect(bb.Min, bb.Max);
        bool clicked = hovered && ImGui::IsMouseClicked(0);

        if (clicked) {
            if (g_active_combo_id == item_id) {
                g_active_combo_id = 0;
            } else {
                g_active_combo_id = item_id;
            }
        }

        bool open = (g_active_combo_id == item_id);
        float target_open = open ? 1.0f : 0.0f;
        anim.open_t += (target_open - anim.open_t) * (1.0f - expf(-24.0f * dt));

        float target_hover = hovered ? 1.0f : 0.0f;
        anim.hover_t += (target_hover - anim.hover_t) * (1.0f - expf(-20.0f * dt));

        ImDrawList* draw = window->DrawList;

        if (hovered) {
            draw->AddRectFilled(bb.Min, bb.Max, IM_COL32(255, 255, 255, 8), 4.0f);
        }

        if (font) ImGui::PushFont(font);
        ImVec2 label_sz = ImGui::CalcTextSize(label);
        draw->AddText(ImVec2(bb.Min.x + 6.0f, bb.Min.y + (height - label_sz.y) * 0.5f), IM_COL32(190, 190, 200, 255), label);

        ImU32 col_bg = IM_COL32(20, 20, 26, 255);
        ImU32 col_border_norm = LerpColor(IM_COL32(36, 36, 46, 255), IM_COL32(65, 65, 80, 255), anim.hover_t);
        ImU32 col_border_open = IM_COL32(229, 9, 20, 255);
        ImU32 col_border = LerpColor(col_border_norm, col_border_open, anim.open_t);

        draw->AddRectFilled(box_bb.Min, box_bb.Max, col_bg, 5.0f);
        draw->AddRect(box_bb.Min, box_bb.Max, col_border, 5.0f, 0, 1.0f);

        ImVec2 text_pos(box_bb.Min.x + 8.0f, box_bb.Min.y + (box_h - val_sz.y) * 0.5f);
        draw->AddText(text_pos, IM_COL32(220, 220, 230, 255), preview_str);
        if (font) ImGui::PopFont();

        draw->AddCircleFilled(ImVec2(box_bb.Max.x - 9.0f, box_bb.Min.y + box_h * 0.5f), 2.5f, IM_COL32(229, 9, 20, 255));

        if (open || anim.open_t > 0.01f) {
            int safe_count = (items_count > 16) ? 16 : items_count;
            float popup_h = (float)safe_count * 25.0f + 4.0f;
            ImRect pop_bb(ImVec2(box_bb.Min.x, box_bb.Max.y + 2.0f), ImVec2(box_bb.Max.x, box_bb.Max.y + 2.0f + popup_h * anim.open_t));
            g_active_popup.id = item_id;
            g_active_popup.box_bb = box_bb;
            g_active_popup.pop_bb = pop_bb;
            g_active_popup.current_item = current_item;
            for (int i = 0; i < safe_count; ++i) {
                g_active_popup.items[i] = items[i];
            }
            g_active_popup.items_count = safe_count;
            g_active_popup.open_t = anim.open_t;
            g_active_popup.font = font;
        }

        return value_changed;
    }

    void RenderActivePopups(float dt) {
        if (g_active_popup.id == 0 || g_active_popup.open_t <= 0.01f) {
            return;
        }

        if (ImGui::IsMouseClicked(0)) {
            if (!ImGui::IsMouseHoveringRect(g_active_popup.pop_bb.Min, g_active_popup.pop_bb.Max) &&
                !ImGui::IsMouseHoveringRect(g_active_popup.box_bb.Min, g_active_popup.box_bb.Max)) {
                g_active_combo_id = 0;
            }
        }

        ImDrawList* fg_draw = ImGui::GetForegroundDrawList();

        fg_draw->AddRectFilled(
            ImVec2(g_active_popup.pop_bb.Min.x - 2.0f, g_active_popup.pop_bb.Min.y - 1.0f),
            ImVec2(g_active_popup.pop_bb.Max.x + 2.0f, g_active_popup.pop_bb.Max.y + 4.0f),
            IM_COL32(0, 0, 0, (int)(180.0f * g_active_popup.open_t)),
            5.0f
        );

        fg_draw->AddRectFilled(g_active_popup.pop_bb.Min, g_active_popup.pop_bb.Max, IM_COL32(14, 14, 18, 255), 4.0f);
        fg_draw->AddRect(g_active_popup.pop_bb.Min, g_active_popup.pop_bb.Max, IM_COL32(40, 40, 48, 255), 4.0f, 0, 1.0f);

        for (int i = 0; i < g_active_popup.items_count; ++i) {
            float item_y = g_active_popup.pop_bb.Min.y + 2.0f + (float)i * 25.0f;
            if (item_y + 23.0f > g_active_popup.pop_bb.Max.y) break;

            ImRect item_bb(ImVec2(g_active_popup.pop_bb.Min.x + 2.0f, item_y), ImVec2(g_active_popup.pop_bb.Max.x - 2.0f, item_y + 23.0f));
            bool item_hov = ImGui::IsMouseHoveringRect(item_bb.Min, item_bb.Max);

            if (item_hov) {
                fg_draw->AddRectFilled(item_bb.Min, item_bb.Max, IM_COL32(36, 4, 7, 255), 3.0f);
                if (ImGui::IsMouseClicked(0)) {
                    if (g_active_popup.current_item) {
                        *g_active_popup.current_item = i;
                    }
                    g_combo_changed_id = g_active_popup.id;
                    g_combo_changed_val = i;
                    g_active_combo_id = 0;
                }
            }

            ImU32 text_col = (*g_active_popup.current_item == i) ? IM_COL32(235, 15, 30, 255) : (item_hov ? IM_COL32(220, 220, 225, 255) : IM_COL32(140, 140, 145, 255));
            fg_draw->AddText(g_active_popup.font, g_active_popup.font ? g_active_popup.font->FontSize : 12.0f, ImVec2(item_bb.Min.x + 8.0f, item_bb.Min.y + 3.5f), text_col, g_active_popup.items[i]);
        }

        if (g_active_combo_id == 0 && g_active_popup.open_t <= 0.02f) {
            g_active_popup.id = 0;
        }
    }

    bool CustomButton(const char* label, ImVec2 size, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(label);
        ButtonAnim& anim = g_button_anims[item_id];

        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImRect bb(pos, ImVec2(pos.x + size.x, pos.y + size.y));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        bool hovered = false, held = false;
        bool pressed = false;
        if (!IsMouseOverActiveCombo()) {
            pressed = ImGui::ButtonBehavior(bb, item_id, &hovered, &held);
        }

        float target_hover = hovered ? 1.0f : 0.0f;
        anim.hover_t += (target_hover - anim.hover_t) * (1.0f - expf(-20.0f * dt));

        float target_click = held ? 1.0f : 0.0f;
        anim.click_t += (target_click - anim.click_t) * (1.0f - expf(-24.0f * dt));

        ImDrawList* draw = window->DrawList;

        ImU32 col_bg_norm = IM_COL32(229, 9, 20, 255);
        ImU32 col_bg_hov = IM_COL32(245, 25, 38, 255);
        ImU32 col_bg = LerpColor(col_bg_norm, col_bg_hov, anim.hover_t);

        draw->AddRectFilled(bb.Min, bb.Max, col_bg, 14.0f);

        ImFont* font = Menu::Get().font_bold ? Menu::Get().font_bold : Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        ImVec2 sz = ImGui::CalcTextSize(label);
        ImVec2 tpos(bb.Min.x + (bb.GetWidth() - sz.x) * 0.5f, bb.Min.y + (bb.GetHeight() - sz.y) * 0.5f + anim.click_t * 1.0f);
        draw->AddText(tpos, IM_COL32(255, 255, 255, 255), label);
        if (font) ImGui::PopFont();

        return pressed;
    }

    bool CustomColorEdit(const char* label, ImU32* color, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(label);
        float width = ImGui::GetContentRegionAvail().x;
        float height = 24.0f;
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImRect bb(pos, ImVec2(pos.x + width, pos.y + height));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        ImDrawList* draw = window->DrawList;
        ImFont* font = Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        ImVec2 label_sz = ImGui::CalcTextSize(label);
        ImVec2 label_pos(bb.Min.x, bb.Min.y + (height - label_sz.y) * 0.5f);
        draw->AddText(label_pos, IM_COL32(125, 125, 130, 255), label);
        if (font) ImGui::PopFont();

        float swatch_w = 42.0f;
        float swatch_h = 16.0f;
        ImVec2 swatch_pos(bb.Max.x - swatch_w, bb.Min.y + (height - swatch_h) * 0.5f);
        ImVec4 col_f4 = ImGui::ColorConvertU32ToFloat4(*color);

        ImGui::SetCursorScreenPos(swatch_pos);
        std::string col_id = std::string("##ce_") + label;
        bool changed = false;
        if (ImGui::ColorEdit4(col_id.c_str(), (float*)&col_f4, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar)) {
            *color = ImGui::ColorConvertFloat4ToU32(col_f4);
            changed = true;
        }
        return changed;
    }

    bool BeginSmoothChild(const char* id, ImVec2 size, float* scroll_target, float* scroll_current, float dt) {
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoBackground;
        bool res = ImGui::BeginChild(id, size, false, flags);
        if (!res) return false;

        if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && !IsMouseOverActiveCombo()) {
            float wheel = ImGui::GetIO().MouseWheel;
            if (wheel != 0.0f) {
                *scroll_target -= wheel * 45.0f;
            }
        }

        float max_scroll = ImGui::GetScrollMaxY();
        if (*scroll_target < 0.0f) *scroll_target = 0.0f;
        if (*scroll_target > max_scroll) *scroll_target = max_scroll;

        *scroll_current += (*scroll_target - *scroll_current) * (1.0f - expf(-20.0f * dt));
        if (fabsf(*scroll_current - *scroll_target) < 0.2f) {
            *scroll_current = *scroll_target;
        }

        ImGui::SetScrollY(*scroll_current);
        return true;
    }

    void EndSmoothChild(float* scroll_target, float* scroll_current, float dt) {
        float max_scroll = ImGui::GetScrollMaxY();
        if (*scroll_target > max_scroll) *scroll_target = max_scroll;
        if (*scroll_target < 0.0f) *scroll_target = 0.0f;
        ImGui::EndChild();
    }

    bool BeginCard(const char* title, ImVec2 size, float dt) {
        return BeginCard(title, size, nullptr, nullptr, dt);
    }

    bool BeginCard(const char* title, ImVec2 size, float* scroll_target, float* scroll_current, float dt) {
        ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(11, 11, 15, 255));
        ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(24, 24, 32, 255));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 8.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));

        char child_name[64];
        snprintf(child_name, sizeof(child_name), "card_%s", title);
        bool ret = ImGui::BeginChild(child_name, size, true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

        if (scroll_target && scroll_current) {
            if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && !IsMouseOverActiveCombo()) {
                float wheel = ImGui::GetIO().MouseWheel;
                if (wheel != 0.0f) {
                    *scroll_target -= wheel * 40.0f;
                }
            }
            float max_scroll = ImGui::GetScrollMaxY();
            if (*scroll_target < 0.0f) *scroll_target = 0.0f;
            if (*scroll_target > max_scroll) *scroll_target = max_scroll;

            *scroll_current += (*scroll_target - *scroll_current) * (1.0f - expf(-20.0f * dt));
            if (fabsf(*scroll_current - *scroll_target) < 0.2f) {
                *scroll_current = *scroll_target;
            }
            ImGui::SetScrollY(*scroll_current);
        }

        ImFont* font_bold = Menu::Get().font_bold ? Menu::Get().font_bold : Menu::Get().font_regular;
        if (font_bold) ImGui::PushFont(font_bold);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.0f);
        ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%s", title);
        if (font_bold) ImGui::PopFont();
        ImGui::Dummy(ImVec2(0.0f, 6.0f));

        return ret;
    }

    void EndCard() {
        EndCard(nullptr, nullptr, 0.0f);
    }

    void EndCard(float* scroll_target, float* scroll_current, float dt) {
        if (scroll_target && scroll_current) {
            float max_scroll = ImGui::GetScrollMaxY();
            if (*scroll_target > max_scroll) *scroll_target = max_scroll;
            if (*scroll_target < 0.0f) *scroll_target = 0.0f;

            if (max_scroll > 5.0f) {
                ImDrawList* draw = ImGui::GetWindowDrawList();
                ImVec2 wpos = ImGui::GetWindowPos();
                ImVec2 wsz = ImGui::GetWindowSize();
                float bar_w = 3.0f;
                float bar_x = wpos.x + wsz.x - bar_w - 4.0f;
                float track_y = wpos.y + 10.0f;
                float track_h = wsz.y - 20.0f;

                float thumb_ratio = wsz.y / (wsz.y + max_scroll);
                float thumb_h = ImMax(track_h * thumb_ratio, 24.0f);
                float thumb_y = track_y + (track_h - thumb_h) * (*scroll_current / max_scroll);

                draw->AddRectFilled(ImVec2(bar_x, thumb_y), ImVec2(bar_x + bar_w, thumb_y + thumb_h), IM_COL32(229, 9, 20, 240), 1.5f);
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor(2);
    }

    bool CustomColorSquare(const char* label, ImU32* color, float dt) {
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        if (window->SkipItems) return false;

        ImGuiID item_id = window->GetID(label);
        float width = ImGui::GetContentRegionAvail().x;
        float height = 28.0f;
        ImVec2 pos = ImGui::GetCursorScreenPos();
        ImRect bb(pos, ImVec2(pos.x + width, pos.y + height));
        ImGui::ItemSize(bb);
        if (!ImGui::ItemAdd(bb, item_id)) return false;

        float sq_sz = 18.0f;
        ImRect sq_bb(ImVec2(bb.Max.x - sq_sz - 6.0f, bb.Min.y + (height - sq_sz) * 0.5f), ImVec2(bb.Max.x - 6.0f, bb.Min.y + (height - sq_sz) * 0.5f + sq_sz));

        bool hovered = !IsMouseOverActiveCombo() && ImGui::IsMouseHoveringRect(bb.Min, bb.Max);
        bool clicked = hovered && ImGui::IsMouseClicked(0);

        if (clicked) {
            ImGui::OpenPopup(label);
        }

        ImDrawList* draw = window->DrawList;
        if (hovered) {
            draw->AddRectFilled(bb.Min, bb.Max, IM_COL32(255, 255, 255, 8), 4.0f);
        }

        ImFont* font = Menu::Get().font_regular;
        if (font) ImGui::PushFont(font);
        ImVec2 text_sz = ImGui::CalcTextSize(label);
        ImVec2 text_pos(bb.Min.x + 6.0f, bb.Min.y + (height - text_sz.y) * 0.5f);
        draw->AddText(text_pos, IM_COL32(190, 190, 200, 255), label);
        if (font) ImGui::PopFont();

        draw->AddRectFilled(sq_bb.Min, sq_bb.Max, *color, 3.0f);
        draw->AddRect(sq_bb.Min, sq_bb.Max, IM_COL32(60, 60, 75, 255), 3.0f, 0, 1.2f);

        if (ImGui::BeginPopup(label)) {
            ImVec4 col_v4 = ImColor(*color);
            if (ImGui::ColorPicker4("##picker", (float*)&col_v4, ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoInputs)) {
                *color = ImColor(col_v4);
            }
            ImGui::EndPopup();
        }

        return clicked;
    }
}
