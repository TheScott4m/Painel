#pragma once

#include <windows.h>
#include <d3d11.h>
#include <imgui.h>
#include "esp_renderer.h"

class App;

class Menu {
public:
    static Menu& Get() {
        static Menu instance;
        return instance;
    }

    void Initialize(ID3D11Device* device);

    static void Render(App& app, EspOptions& opts, EspColors& colors,
                       ImTextureID logo, int logoW, int logoH)
    {
        Get().RenderInstance(app, opts, colors, logo, logoW, logoH);
    }

    void RenderInstance(App& app, EspOptions& opts, EspColors& colors,
                        ImTextureID logo, int logoW, int logoH);

    void Sync(App& app, EspOptions& opts, EspColors& colors);

    bool IsMouseOver(const POINT& pt) const;

    ImVec2 menu_pos = ImVec2(100.0f, 100.0f);
    ImVec2 menu_size = ImVec2(680.0f, 440.0f);

    ImFont* font_regular = nullptr;
    ImFont* font_bold = nullptr;
    ImFont* font_sub = nullptr;
    ImFont* font_small = nullptr;

    ID3D11Device* device_ptr = nullptr;
    ID3D11ShaderResourceView* avatar_texture = nullptr;
    ID3D11ShaderResourceView* banner_texture = nullptr;
    ID3D11ShaderResourceView* combined_texture = nullptr;
    ID3D11ShaderResourceView* logo_texture = nullptr;
    int logo_w = 0;
    int logo_h = 0;

    float profile_expand_t = 0.0f;
    bool profile_expanded = false;
    float transition_t = 0.0f;
    bool transition_active = false;
    float anim_time = 0.0f;
    float profile_shimmer_t = 0.0f;
    float card_hover_t = 0.0f;

    float sidebar_indicator_y = 0.0f;
    bool sidebar_indicator_init = false;

    int current_tab = 3;
    int subtab_combat = 0;
    int subtab_visuals = 1;
    int subtab_exploits = 0;
    int subtab_settings = 0;
    int language = 0;

    bool aim_legit = false;
    uint64_t aim_legit_enable_time = 0;
    bool aim_neck = false;
    uint64_t aim_neck_enable_time = 0;
    bool precision_aim_risk = false;
    bool precision_memory = false;
    int aim_keybind = VK_LBUTTON;
    int delay_idx = 0;
    int aim_mode_idx = 0;
    int mode_idx = 0;
    bool aim_assistance_enabled = false;

    bool aimbot_mem_enabled = false;
    bool mem_vis_check = false;
    bool mem_fov_circle = false;
    int mem_mode_idx = 0;
    float mem_fov = 50.0f;
    float mem_dist = 50.0f;

    bool silent_aim = false;
    bool silent_vis_check = false;
    bool silent_fov_circle = false;
    bool silent_miss_chance = false;
    bool silent_head_trick = false;
    float silent_fov = 80.0f;
    float silent_dist = 100.0f;

    bool esp_enabled = true;
    bool esp_box = true;
    int box_style_idx = 0;
    bool esp_health_bar = true;
    bool esp_snap_lines = true;
    bool esp_distance = true;
    bool esp_name = true;
    bool esp_skeleton = true;
    bool esp_weapon = false;
    bool esp_vis_check = false;
    bool bugar_f11 = false;
    bool watermark = true;

    bool box_filled = false;
    int hp_style_idx = 0;
    int snap_pos_idx = 0;
    float render_dist = 60.0f;
    float esp_thickness = 1.0f;
    float esp_text_size = 13.0f;
    ImU32 box_color = IM_COL32(255, 25, 45, 240);
    ImU32 lines_color = IM_COL32(255, 40, 60, 200);

    bool no_recoil = false;
    bool aimlock = false;
    bool no_hit_delay = false;
    bool bugar_pixel = false;
    bool no_fire_delay = false;
    bool atribuir_arma = false;
    bool medkit_fast = false;
    bool verified_badge = false;
    bool alok_buffer = false;

    bool spinbot = false;
    bool anti_aim = false;
    float spinbot_speed = 50.0f;
    int spinbot_direction_idx = 0;
    int spinbot_pitch_idx = 0;

    bool stream_mode = false;
    bool chams_active = false;
    bool active_functions = false;
    bool bypass_guard = false;
    bool esp_started = false;
    uint64_t esp_start_time = 0;

    int legit_bone_idx = 1;
    int mem_bone_idx = 0;
    int t_mode_idx = 0;
    int mem_t_mode = 0;

    bool initialized = false;

private:
    Menu() = default;
    ~Menu() = default;

    float left_scroll_target = 0.0f;
    float left_scroll_current = 0.0f;
    float right_scroll_target = 0.0f;
    float right_scroll_current = 0.0f;
};
