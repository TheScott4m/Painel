#include "menu.h"
#include "i18n.h"
#include "app.h"
#include "aim_config.h"
#include "config_manager.h"
#include "custom_widgets.h"
#include "bypass_cleaner.h"
#include "icons.h"
#include "profile_assets.h"
#include "logo_data.h"
#include "logo_texture.h"
#include "roboto_font.h"
#include "overlay.h"
#include "discord_manager.h"
#include <imgui_internal.h>
#include <cstdio>
#include <cmath>
#include <string>
#include <vector>

extern Overlay* g_overlay;

static ID3D11ShaderResourceView* CreateTextureFromRGBA(ID3D11Device* device, const unsigned char* data, int width, int height) {
    if (!device || !data || width <= 0 || height <= 0) return nullptr;

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA sub = {};
    sub.pSysMem = data;
    sub.SysMemPitch = width * 4;

    ID3D11Texture2D* tex = nullptr;
    HRESULT hr = device->CreateTexture2D(&desc, &sub, &tex);
    if (FAILED(hr) || !tex) return nullptr;

    ID3D11ShaderResourceView* srv = nullptr;
    D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {};
    srv_desc.Format = desc.Format;
    srv_desc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srv_desc.Texture2D.MipLevels = 1;
    hr = device->CreateShaderResourceView(tex, &srv_desc, &srv);
    tex->Release();
    return srv;
}

void Menu::Initialize(ID3D11Device* device) {
    if (initialized) return;

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;

    ImFontConfig cfg;
    cfg.OversampleH = 3;
    cfg.OversampleV = 3;
    cfg.PixelSnapH = true;

    static const ImWchar glyph_ranges[] = {
        0x0020, 0x00FF,
        0x0100, 0x017F,
        0x0400, 0x052F,
        0x2000, 0x206F,
        0x2190, 0x21FF,
        0
    };

    cfg.FontDataOwnedByAtlas = false;
    font_regular = io.Fonts->AddFontFromMemoryTTF((void*)Fonts::k_roboto_regular, sizeof(Fonts::k_roboto_regular), 15.5f, &cfg, glyph_ranges);
    font_sub = io.Fonts->AddFontFromMemoryTTF((void*)Fonts::k_roboto_medium, sizeof(Fonts::k_roboto_medium), 14.0f, &cfg, glyph_ranges);
    font_small = io.Fonts->AddFontFromMemoryTTF((void*)Fonts::k_roboto_regular, sizeof(Fonts::k_roboto_regular), 12.5f, &cfg, glyph_ranges);
    font_bold = io.Fonts->AddFontFromMemoryTTF((void*)Fonts::k_roboto_bold, sizeof(Fonts::k_roboto_bold), 17.0f, &cfg, glyph_ranges);

    if (!font_regular) {
        cfg.FontDataOwnedByAtlas = true;
        const char* fallback_paths[] = {
            "C:\\Windows\\Fonts\\segoeui.ttf",
            "C:\\Windows\\Fonts\\arial.ttf"
        };
        for (const char* path : fallback_paths) {
            FILE* f = nullptr;
            if (fopen_s(&f, path, "rb") == 0 && f) {
                fclose(f);
                font_regular = io.Fonts->AddFontFromFileTTF(path, 15.5f, &cfg, glyph_ranges);
                if (!font_sub) font_sub = io.Fonts->AddFontFromFileTTF(path, 14.0f, &cfg, glyph_ranges);
                if (!font_small) font_small = io.Fonts->AddFontFromFileTTF(path, 12.5f, &cfg, glyph_ranges);
                break;
            }
        }
    }
    if (!font_regular) font_regular = io.Fonts->AddFontDefault();
    if (!font_sub) font_sub = font_regular;
    if (!font_small) font_small = font_regular;
    if (!font_bold) font_bold = font_regular;

    if (device) {
        device_ptr = device;
        DiscordManager::Get().Initialize();
        Icons::Initialize(device);
        avatar_texture = CreateTextureFromRGBA(device, g_pfp_avatar_data, g_pfp_avatar_width, g_pfp_avatar_height);
        banner_texture = CreateTextureFromRGBA(device, g_pfp_banner_data, g_pfp_banner_width, g_pfp_banner_height);
        combined_texture = CreateTextureFromRGBA(device, g_pfp_combined_data, g_pfp_combined_width, g_pfp_combined_height);

        UINT lw = 0, lh = 0;
        if (SUCCEEDED(CreateSrvFromPngMemory(device, cs2::k_logo_png, sizeof(cs2::k_logo_png), &logo_texture, lw, lh))) {
            logo_w = (int)lw;
            logo_h = (int)lh;
        }
    }

    initialized = true;
}

void Menu::RenderInstance(App& app, EspOptions& opts, EspColors& colors,
                          ImTextureID logo, int logoW, int logoH)
{
    float dt = ImGui::GetIO().DeltaTime;
    if (dt <= 0.0f || dt > 0.1f) dt = 1.0f / 60.0f;

    AimConfig& cfg = app.EditAimConfig();

    static bool s_synced_from_opts = false;
    if (!s_synced_from_opts) {
        stream_mode = opts.streamMode;
        language = i18n::GetLanguage();
        s_synced_from_opts = true;
    }
    i18n::SetLanguage(language);

    anim_time += dt;

    if (transition_active) {
        transition_t += dt * 2.2f;
        if (transition_t >= 1.0f) {
            transition_active = false;
            transition_t = 0.0f;
        }
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));

    ImGui::PushStyleColor(ImGuiCol_WindowBg, IM_COL32(8, 8, 11, 255));
    ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(20, 20, 26, 255));

    ImVec2 menu_size(680.0f, 440.0f);
    ImGui::SetNextWindowSize(menu_size, ImGuiCond_Always);

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoCollapse |
                             ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoScrollWithMouse;

    if (ImGui::Begin("##AD_MAIN_PANEL", nullptr, flags)) {
        ImVec2 win_pos = ImGui::GetWindowPos();
        menu_pos = win_pos;
        this->menu_size = menu_size;
        ImRect drag_area(win_pos, ImVec2(win_pos.x + menu_size.x - 225.0f, win_pos.y + 46.0f));
        static bool is_dragging = false;
        static ImVec2 drag_offset(0.0f, 0.0f);

        if (ImGui::IsMouseClicked(0) && ImGui::IsMouseHoveringRect(drag_area.Min, drag_area.Max)) {
            if (!ImGui::IsAnyItemHovered() && !ImGui::IsAnyItemActive() && !Widgets::IsMouseOverActiveCombo()) {
                is_dragging = true;
                drag_offset = ImVec2(ImGui::GetIO().MousePos.x - win_pos.x, ImGui::GetIO().MousePos.y - win_pos.y);
            }
        }
        if (is_dragging) {
            if (ImGui::IsMouseDown(0)) {
                ImVec2 new_pos(ImGui::GetIO().MousePos.x - drag_offset.x, ImGui::GetIO().MousePos.y - drag_offset.y);
                ImGui::SetWindowPos("##AD_MAIN_PANEL", new_pos);
                win_pos = new_pos;
            } else {
                is_dragging = false;
            }
        }

        ImDrawList* draw = ImGui::GetWindowDrawList();

        ImTextureID active_logo = logo ? logo : (ImTextureID)logo_texture;
        int active_w = (logoW > 0) ? logoW : logo_w;
        int active_h = (logoH > 0) ? logoH : logo_h;

        if (active_logo) {
            float aspect = (active_w > 0 && active_h > 0) ? ((float)active_w / (float)active_h) : (1158.0f / 316.0f);
            float target_w = 110.0f;
            float target_h = target_w / aspect;
            if (target_h > 32.0f) {
                target_h = 32.0f;
                target_w = target_h * aspect;
            }
            float lx = win_pos.x + 69.0f - target_w * 0.5f;
            float ly = win_pos.y + 24.0f - target_h * 0.5f;

            draw->AddCircleFilled(ImVec2(win_pos.x + 69.0f, win_pos.y + 24.0f), 22.0f, IM_COL32(229, 9, 20, 15), 32);
            draw->AddImage(active_logo, ImVec2(lx, ly), ImVec2(lx + target_w, ly + target_h));
        } else {
            Icons::DrawLogoV(draw, ImVec2(win_pos.x + 69.0f, win_pos.y + 24.0f), 26.0f);
        }

        if (font_small) ImGui::PushFont(font_small);
        draw->AddText(ImVec2(win_pos.x + 16.0f, win_pos.y + 60.0f), IM_COL32(110, 110, 120, 255), i18n::T(i18n::Key::CatAimbot));
        if (font_small) ImGui::PopFont();

        ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 8.0f, win_pos.y + 78.0f));
        if (Widgets::CustomSidebarTab("tab_legitbot", 0, i18n::T(i18n::Key::TabLegitBot), current_tab == 0, dt)) {
            current_tab = 0;
            transition_active = true;
            transition_t = 0.0f;
        }

        ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 8.0f, win_pos.y + 116.0f));
        if (Widgets::CustomSidebarTab("tab_visuals", 1, i18n::T(i18n::Key::TabVisuals), current_tab == 1, dt)) {
            current_tab = 1;
            transition_active = true;
            transition_t = 0.0f;
        }

        ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 8.0f, win_pos.y + 154.0f));
        if (Widgets::CustomSidebarTab("tab_exploits", 2, i18n::T(i18n::Key::TabExploits), current_tab == 2, dt)) {
            current_tab = 2;
            transition_active = true;
            transition_t = 0.0f;
        }

        if (font_small) ImGui::PushFont(font_small);
        draw->AddText(ImVec2(win_pos.x + 16.0f, win_pos.y + 200.0f), IM_COL32(110, 110, 120, 255), i18n::T(i18n::Key::CatConfig));
        if (font_small) ImGui::PopFont();

        ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 8.0f, win_pos.y + 218.0f));
        if (Widgets::CustomSidebarTab("tab_settings", 4, i18n::T(i18n::Key::TabSettings), current_tab == 3, dt)) {
            current_tab = 3;
            transition_active = true;
            transition_t = 0.0f;
        }

        float avatar_cx = win_pos.x + 24.0f;
        float avatar_cy = win_pos.y + 406.0f;
        float avatar_r = 14.0f;

        ID3D11ShaderResourceView* avatarSrv = DiscordManager::Get().GetAvatarTexture(device_ptr);
        if (!avatarSrv) avatarSrv = avatar_texture;

        if (avatarSrv) {
            draw->AddImageRounded((ImTextureID)avatarSrv,
                                  ImVec2(avatar_cx - avatar_r, avatar_cy - avatar_r),
                                  ImVec2(avatar_cx + avatar_r, avatar_cy + avatar_r),
                                  ImVec2(0.0f, 0.0f), ImVec2(1.0f, 1.0f),
                                  IM_COL32_WHITE, avatar_r);
            draw->AddCircle(ImVec2(avatar_cx, avatar_cy), avatar_r, IM_COL32(88, 101, 242, 220), 24, 1.2f);
        } else {
            draw->AddCircleFilled(ImVec2(avatar_cx, avatar_cy), avatar_r, IM_COL32(28, 28, 34, 255), 24);
            draw->AddCircle(ImVec2(avatar_cx, avatar_cy), avatar_r, IM_COL32(88, 101, 242, 180), 24, 1.2f);

            std::string disp = DiscordManager::Get().GetDisplayName();
            char initial = disp.empty() ? 'U' : static_cast<char>(toupper(static_cast<unsigned char>(disp[0])));
            char initStr[2] = { initial, '\0' };
            ImFont* font_b = font_bold ? font_bold : font_regular;
            if (font_b) ImGui::PushFont(font_b);
            ImVec2 initSz = font_b ? font_b->CalcTextSizeA(14.0f, FLT_MAX, -1.0f, initStr) : ImVec2(8.0f, 12.0f);
            draw->AddText(ImVec2(avatar_cx - initSz.x * 0.5f, avatar_cy - initSz.y * 0.5f), IM_COL32(230, 230, 240, 255), initStr);
            if (font_b) ImGui::PopFont();
        }

        std::string dispName = DiscordManager::Get().GetDisplayName();
        if (dispName.length() > 12) {
            dispName = dispName.substr(0, 10) + "..";
        }
        std::string handleName = DiscordManager::Get().GetHandleName();
        if (handleName.length() > 14) {
            handleName = handleName.substr(0, 12) + "..";
        }

        ImFont* font_b = font_bold ? font_bold : font_regular;
        if (font_b) ImGui::PushFont(font_b);
        draw->AddText(ImVec2(avatar_cx + 18.0f, avatar_cy - 12.0f), IM_COL32(240, 240, 245, 255), dispName.c_str());
        if (font_b) ImGui::PopFont();

        if (font_small) ImGui::PushFont(font_small);
        draw->AddText(ImVec2(avatar_cx + 18.0f, avatar_cy + 2.0f), IM_COL32(115, 115, 125, 255), handleName.c_str());
        if (font_small) ImGui::PopFont();

        if (current_tab == 0) {
            const char* combat_subs[] = { i18n::T(i18n::Key::SubAimbot), i18n::T(i18n::Key::SubAimMemory) };
            ImVec2 subtab_pos(win_pos.x + 340.0f, win_pos.y + 10.0f);
            Widgets::SubTabBar("subtab_combat", &subtab_combat, combat_subs, 2, subtab_pos, dt);
        } else if (current_tab == 1) {
            const char* visuals_subs[] = { i18n::T(i18n::Key::SubChams), i18n::T(i18n::Key::SubEsp) };
            ImVec2 subtab_pos(win_pos.x + 380.0f, win_pos.y + 10.0f);
            Widgets::SubTabBar("subtab_visuals", &subtab_visuals, visuals_subs, 2, subtab_pos, dt);
        } else if (current_tab == 2) {
            const char* exploits_subs[] = { i18n::T(i18n::Key::SubExploits) };
            ImVec2 subtab_pos(win_pos.x + 420.0f, win_pos.y + 10.0f);
            Widgets::SubTabBar("subtab_exploits", &subtab_exploits, exploits_subs, 1, subtab_pos, dt);
        } else if (current_tab == 3) {
            const char* settings_subs[] = { i18n::T(i18n::Key::SubMisc) };
            ImVec2 subtab_pos(win_pos.x + 265.0f, win_pos.y + 10.0f);
            Widgets::SubTabBar("subtab_settings", &subtab_settings, settings_subs, 1, subtab_pos, dt);
        }

        if (transition_active) {
            float start_x = win_pos.x + 138.0f;
            float total_w = menu_size.x - 138.0f;
            float sweep_x = start_x + total_w * transition_t;
            float beam_alpha = sinf(transition_t * 3.14159265f);
            float beam_y = win_pos.y + 46.0f;
            float half_len = 50.0f;

            ImU32 col_glow = IM_COL32(235, 15, 30, (int)(115 * beam_alpha));
            ImU32 col_core = IM_COL32(255, 75, 95, (int)(240 * beam_alpha));

            draw->AddLine(ImVec2(ImMax(start_x, sweep_x - half_len), beam_y), ImVec2(ImMin(start_x + total_w, sweep_x + half_len), beam_y), col_glow, 3.0f);
            draw->AddLine(ImVec2(ImMax(start_x, sweep_x - 18.0f), beam_y), ImVec2(ImMin(start_x + total_w, sweep_x + 18.0f), beam_y), col_core, 1.5f);
        }

        float card_w = 250.0f;
        float card_h = menu_size.y - 60.0f;

        if (current_tab == 0) {
            if (subtab_combat == 0) {
                ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 152.0f, win_pos.y + 50.0f));
                if (Widgets::BeginCard(i18n::T(i18n::Key::CardMisc), ImVec2(card_w, card_h), &left_scroll_target, &left_scroll_current, dt)) {
                    bool wasLegit = aim_legit;
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::AimLegit), &aim_legit, dt);
                    if (aim_legit && !wasLegit) {
                        aim_legit_enable_time = GetTickCount64();
                    }
                    if (aim_legit) {
                        uint64_t elapsed = GetTickCount64() - aim_legit_enable_time;
                        if (font_small) ImGui::PushFont(font_small);
                        if (elapsed < 5000) {
                            int sec = (int)((5000 - elapsed + 999) / 1000);
                            ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "  (%ds)", sec);
                        } else {
                            ImGui::TextColored(ImVec4(0.2f, 0.95f, 0.35f, 1.0f), "  %s", i18n::T(i18n::Key::StatusActiveParen));
                        }
                        if (font_small) ImGui::PopFont();
                    }
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));

                    bool wasNeck = aim_neck;
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::AimNeck), &aim_neck, dt);
                    if (aim_neck && !wasNeck) {
                        aim_neck_enable_time = GetTickCount64();
                    }
                    if (aim_neck) {
                        uint64_t elapsed = GetTickCount64() - aim_neck_enable_time;
                        if (font_small) ImGui::PushFont(font_small);
                        if (elapsed < 5000) {
                            int sec = (int)((5000 - elapsed + 999) / 1000);
                            ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "  (%ds)", sec);
                        } else {
                            ImGui::TextColored(ImVec4(0.2f, 0.95f, 0.35f, 1.0f), "  %s", i18n::T(i18n::Key::StatusActiveParen));
                        }
                        if (font_small) ImGui::PopFont();
                    }
                    ImGui::Dummy(ImVec2(0.0f, 8.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::NoRecoil), &no_recoil, dt);
                    ImGui::Dummy(ImVec2(0.0f, 8.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::PrecisionAimRisk), &precision_aim_risk, dt);
                    ImGui::Dummy(ImVec2(0.0f, 8.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::PrecisionMemory), &precision_memory, dt);
                    Widgets::EndCard(&left_scroll_target, &left_scroll_current, dt);
                }

                ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 414.0f, win_pos.y + 50.0f));
                if (Widgets::BeginCard(i18n::T(i18n::Key::CardAimAssistance), ImVec2(card_w, card_h), &right_scroll_target, &right_scroll_current, dt)) {
                    Widgets::CustomKeybind(i18n::T(i18n::Key::Keybind), &aim_keybind, dt);
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));
                    static const char* delay_items[] = { "Inst", "10ms", "25ms", "50ms" };
                    Widgets::CustomCombo(i18n::T(i18n::Key::Delay), &delay_idx, delay_items, 4, dt);
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));
                    const char* aim_mode_items[] = { i18n::T(i18n::Key::OptEsp), i18n::T(i18n::Key::OptMemory), i18n::T(i18n::Key::OptHybrid) };
                    Widgets::CustomCombo(i18n::T(i18n::Key::AimMode), &aim_mode_idx, aim_mode_items, 3, dt);
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));
                    const char* mode_items[] = { i18n::T(i18n::Key::OptFull), i18n::T(i18n::Key::OptFov), i18n::T(i18n::Key::OptNearest) };
                    Widgets::CustomCombo(i18n::T(i18n::Key::Mode), &mode_idx, mode_items, 3, dt);
                    ImGui::Dummy(ImVec2(0.0f, 16.0f));
                    if (Widgets::CustomButton(i18n::T(i18n::Key::LoadAssist), ImVec2(ImGui::GetContentRegionAvail().x, 34.0f), dt)) {
                        aim_assistance_enabled = true;
                    }
                    ImGui::Dummy(ImVec2(0.0f, 8.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::Enabled), &aim_assistance_enabled, dt);
                    Widgets::EndCard(&right_scroll_target, &right_scroll_current, dt);
                }
            } else if (subtab_combat == 1) {
                ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 152.0f, win_pos.y + 50.0f));
                if (Widgets::BeginCard(i18n::T(i18n::Key::CardAimBotMemory), ImVec2(card_w, card_h), &left_scroll_target, &left_scroll_current, dt)) {
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::AimBot), &aimbot_mem_enabled, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::VisCheck), &mem_vis_check, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::FovCircle), &mem_fov_circle, dt);
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));
                    const char* mem_modes[] = { i18n::T(i18n::Key::OptSafeBoneSwap), i18n::T(i18n::Key::OptHeadOnly), i18n::T(i18n::Key::OptDynamic) };
                    Widgets::CustomCombo(i18n::T(i18n::Key::Mode), &mem_mode_idx, mem_modes, 3, dt);
                    ImGui::Dummy(ImVec2(0.0f, 8.0f));
                    Widgets::CustomSliderFloat(i18n::T(i18n::Key::Fov), &mem_fov, 5.0f, 180.0f, "%.0f", dt);
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));
                    Widgets::CustomSliderFloat(i18n::T(i18n::Key::Distance), &mem_dist, 5.0f, 300.0f, "%.0f", dt);
                    Widgets::EndCard(&left_scroll_target, &left_scroll_current, dt);
                }

                ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 414.0f, win_pos.y + 50.0f));
                if (Widgets::BeginCard(i18n::T(i18n::Key::CardSilentAim), ImVec2(card_w, card_h), &right_scroll_target, &right_scroll_current, dt)) {
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::SilentAim), &silent_aim, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::VisCheck), &silent_vis_check, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::FovCircle), &silent_fov_circle, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::MissChance), &silent_miss_chance, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::HeadTrick), &silent_head_trick, dt);
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));
                    Widgets::CustomSliderFloat(i18n::T(i18n::Key::Fov), &silent_fov, 5.0f, 180.0f, "%.0f", dt);
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));
                    Widgets::CustomSliderFloat(i18n::T(i18n::Key::Distance), &silent_dist, 5.0f, 300.0f, "%.0f", dt);
                    Widgets::EndCard(&right_scroll_target, &right_scroll_current, dt);
                }
            }
        } else if (current_tab == 1) {
            if (subtab_visuals == 0) {
                ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 152.0f, win_pos.y + 50.0f));
                if (Widgets::BeginCard(i18n::T(i18n::Key::CardVisuals), ImVec2(card_w, card_h), &left_scroll_target, &left_scroll_current, dt)) {
                    if (Widgets::CustomButton(i18n::T(i18n::Key::BtnChamsNormal), ImVec2(ImGui::GetContentRegionAvail().x, 34.0f), dt)) {
                        opts.chams = !opts.chams;
                        chams_active = opts.chams;
                    }
                    ImGui::Dummy(ImVec2(0.0f, 10.0f));
                    if (Widgets::CustomButton(i18n::T(i18n::Key::BtnChamsStream), ImVec2(ImGui::GetContentRegionAvail().x, 34.0f), dt)) {
                        opts.chams = true;
                        chams_active = true;
                        opts.streamMode = true;
                        stream_mode = true;
                    }
                    Widgets::EndCard(&left_scroll_target, &left_scroll_current, dt);
                }
            } else if (subtab_visuals == 1) {
                ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 152.0f, win_pos.y + 50.0f));
                if (Widgets::BeginCard(i18n::T(i18n::Key::CardEspOptions), ImVec2(card_w, card_h), &left_scroll_target, &left_scroll_current, dt)) {
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::Enabled), &esp_enabled, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::Box), &esp_box, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    const char* box_styles[] = { i18n::T(i18n::Key::OptFull), i18n::T(i18n::Key::OptCorner) };
                    Widgets::CustomCombo(i18n::T(i18n::Key::BoxStyle), &box_style_idx, box_styles, 2, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::HealthBar), &esp_health_bar, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::SnapLines), &esp_snap_lines, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::Distance), &esp_distance, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::Name), &esp_name, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::Skeleton), &esp_skeleton, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::Weapon), &esp_weapon, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::VisibilityCheck), &esp_vis_check, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::BugarF11), &bugar_f11, dt);
                    ImGui::Dummy(ImVec2(0.0f, 3.0f));
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::Watermark), &watermark, dt);
                    Widgets::EndCard(&left_scroll_target, &left_scroll_current, dt);
                }

                ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 414.0f, win_pos.y + 50.0f));
                if (Widgets::BeginCard(i18n::T(i18n::Key::CardEspCustom), ImVec2(card_w, card_h), &right_scroll_target, &right_scroll_current, dt)) {
                    Widgets::CustomCheckbox(i18n::T(i18n::Key::BoxFilled), &box_filled, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    const char* hp_styles[] = { i18n::T(i18n::Key::OptLeft), i18n::T(i18n::Key::OptRight), i18n::T(i18n::Key::OptTop) };
                    Widgets::CustomCombo(i18n::T(i18n::Key::HpStyle), &hp_style_idx, hp_styles, 3, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    const char* snap_positions[] = { i18n::T(i18n::Key::OptTop), i18n::T(i18n::Key::OptBottom), i18n::T(i18n::Key::OptCrosshair) };
                    Widgets::CustomCombo(i18n::T(i18n::Key::SnapPos), &snap_pos_idx, snap_positions, 3, dt);
                    ImGui::Dummy(ImVec2(0.0f, 6.0f));
                    Widgets::CustomSliderFloat(i18n::T(i18n::Key::RenderDistance), &render_dist, 10.0f, 250.0f, "%.0fm", dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomSliderFloat(i18n::T(i18n::Key::Thickness), &esp_thickness, 0.5f, 5.0f, "%.1f", dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomSliderFloat(i18n::T(i18n::Key::TextSize), &esp_text_size, 8.0f, 24.0f, "%.1f", dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomColorSquare(i18n::T(i18n::Key::BoxColor), &box_color, dt);
                    ImGui::Dummy(ImVec2(0.0f, 4.0f));
                    Widgets::CustomColorSquare(i18n::T(i18n::Key::LinesColor), &lines_color, dt);
                    Widgets::EndCard(&right_scroll_target, &right_scroll_current, dt);
                }
            }
        } else if (current_tab == 2) {
            float exp_card_w = 360.0f;
            float exp_center_x = win_pos.x + 138.0f + ((menu_size.x - 138.0f) - exp_card_w) * 0.5f;
            ImGui::SetCursorScreenPos(ImVec2(exp_center_x, win_pos.y + 50.0f));
            if (Widgets::BeginCard(i18n::T(i18n::Key::CardSpinBot), ImVec2(exp_card_w, card_h), &right_scroll_target, &right_scroll_current, dt)) {
                Widgets::CustomCheckbox(i18n::T(i18n::Key::SpinBot), &spinbot, dt);
                ImGui::Dummy(ImVec2(0.0f, 6.0f));
                Widgets::CustomCheckbox(i18n::T(i18n::Key::AntiAim), &anti_aim, dt);
                ImGui::Dummy(ImVec2(0.0f, 8.0f));
                Widgets::CustomSliderFloat(i18n::T(i18n::Key::Speed), &spinbot_speed, 0.0f, 100.0f, "%.0f", dt);
                ImGui::Dummy(ImVec2(0.0f, 8.0f));
                const char* directions[] = { i18n::T(i18n::Key::OptRight), i18n::T(i18n::Key::OptLeft), i18n::T(i18n::Key::OptRandom) };
                Widgets::CustomCombo(i18n::T(i18n::Key::Direction), &spinbot_direction_idx, directions, 3, dt);
                ImGui::Dummy(ImVec2(0.0f, 8.0f));
                const char* pitches[] = { i18n::T(i18n::Key::OptNormal), i18n::T(i18n::Key::OptUp), i18n::T(i18n::Key::OptDown), i18n::T(i18n::Key::OptZero) };
                Widgets::CustomCombo(i18n::T(i18n::Key::Pitch), &spinbot_pitch_idx, pitches, 4, dt);
                Widgets::EndCard(&right_scroll_target, &right_scroll_current, dt);
            }
        } else if (current_tab == 3) {
            ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 152.0f, win_pos.y + 50.0f));
            if (Widgets::BeginCard(i18n::T(i18n::Key::CardSettings), ImVec2(card_w, card_h), &left_scroll_target, &left_scroll_current, dt)) {
                static const char* lang_items[] = { "English", "Portugu\xC3\xAAs", "Espa\xC3\xB1ol" };
                if (Widgets::CustomCombo(i18n::T(i18n::Key::Language), &language, lang_items, 3, dt)) {
                    i18n::SetLanguage(language);
                }
                ImGui::Dummy(ImVec2(0.0f, 6.0f));
                Widgets::CustomCheckbox(i18n::T(i18n::Key::StreamMode), &stream_mode, dt);
                ImGui::Dummy(ImVec2(0.0f, 4.0f));
                Widgets::CustomCheckbox(i18n::T(i18n::Key::ActiveFunctions), &active_functions, dt);
                ImGui::Dummy(ImVec2(0.0f, 4.0f));
                if (esp_started && active_functions) {
                    ImGui::TextColored(ImVec4(0.2f, 0.95f, 0.35f, 1.0f), "%s", i18n::T(i18n::Key::StatusActiveConnected));
                } else if (!esp_started) {
                    ImGui::TextColored(ImVec4(0.95f, 0.25f, 0.25f, 1.0f), "%s", i18n::T(i18n::Key::StatusWaitingStart));
                } else {
                    ImGui::TextColored(ImVec4(0.95f, 0.25f, 0.25f, 1.0f), "%s", i18n::T(i18n::Key::StatusDisabled));
                }
                ImGui::Dummy(ImVec2(0.0f, 6.0f));

                if (!esp_started) {
                    if (Widgets::CustomButton(i18n::T(i18n::Key::BtnStartEsp), ImVec2(ImGui::GetContentRegionAvail().x, 34.0f), dt)) {
                        esp_started = true;
                        esp_start_time = GetTickCount64();
                        active_functions = true;
                        if (!app.IsConnected()) {
                            app.Restart();
                        }
                    }
                    ImGui::Dummy(ImVec2(0.0f, 8.0f));
                }

                if (Widgets::CustomButton(i18n::T(i18n::Key::BtnCleaner), ImVec2(ImGui::GetContentRegionAvail().x, 34.0f), dt)) {
                    if (g_overlay) {
                        g_overlay->Hide();
                    }
                    BypassCleaner::RunConsole(&app);
                }
                Widgets::EndCard(&left_scroll_target, &left_scroll_current, dt);
            }

            ImGui::SetCursorScreenPos(ImVec2(win_pos.x + 414.0f, win_pos.y + 50.0f));
            if (Widgets::BeginCard(i18n::T(i18n::Key::CardInfo), ImVec2(card_w, card_h), &right_scroll_target, &right_scroll_current, dt)) {
                std::string infoName = DiscordManager::Get().GetDisplayName();
                std::string infoHandle = DiscordManager::Get().GetHandleName();
                std::string fullDisplay = infoName;
                if (!infoHandle.empty() && infoHandle != "User" && infoHandle != ("@" + infoName)) {
                    fullDisplay += " (" + infoHandle + ")";
                }

                ImGui::TextColored(ImVec4(0.85f, 0.85f, 0.9f, 1.0f), "%s", i18n::T(i18n::Key::InfoName));
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.2f, 0.95f, 0.35f, 1.0f), "%s", fullDisplay.c_str());
                ImGui::Dummy(ImVec2(0.0f, 6.0f));
                ImGui::TextColored(ImVec4(0.85f, 0.85f, 0.9f, 1.0f), "%s", i18n::T(i18n::Key::InfoStatus));
                ImGui::SameLine();
                if (app.IsConnected()) {
                    ImGui::TextColored(ImVec4(0.2f, 0.95f, 0.35f, 1.0f), "%s", i18n::T(i18n::Key::InfoConnected));
                } else {
                    std::string st = app.GetStatus();
                    ImGui::TextColored(ImVec4(0.95f, 0.65f, 0.2f, 1.0f), "%s", st.c_str());
                }
                ImGui::Dummy(ImVec2(0.0f, 6.0f));
                bool is_started = (esp_started && active_functions);
                ImVec4 indicator_col = is_started ? ImVec4(0.2f, 0.95f, 0.35f, 1.0f) : ImVec4(0.95f, 0.25f, 0.25f, 1.0f);

                ImGui::TextColored(ImVec4(0.85f, 0.85f, 0.9f, 1.0f), "%s", i18n::T(i18n::Key::InfoEnemies));
                ImGui::SameLine();
                ImGui::TextColored(indicator_col, "%s", is_started ? i18n::T(i18n::Key::InfoActive) : "0");
                ImGui::Dummy(ImVec2(0.0f, 6.0f));
                ImGui::TextColored(ImVec4(0.85f, 0.85f, 0.9f, 1.0f), "%s", i18n::T(i18n::Key::InfoWorking));
                ImGui::SameLine();
                ImGui::TextColored(indicator_col, "%s", is_started ? i18n::T(i18n::Key::ValTrue) : i18n::T(i18n::Key::ValFalse));
                ImGui::Dummy(ImVec2(0.0f, 12.0f));
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.75f, 1.0f), "%s", i18n::T(i18n::Key::HotkeyDel));
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.75f, 1.0f), "%s", i18n::T(i18n::Key::HotkeyF1));
                ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.75f, 1.0f), "%s", i18n::T(i18n::Key::HotkeyF2));

                Widgets::EndCard(&right_scroll_target, &right_scroll_current, dt);
            }
        }

        Widgets::RenderActivePopups(dt);

        Sync(app, opts, colors);
    }
    ImGui::End();

    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(4);
}

void Menu::Sync(App& app, EspOptions& opts, EspColors& colors) {
    AimConfig& cfg = app.EditAimConfig();

    opts.streamMode = stream_mode;
    colors.box = box_color;
    colors.line = lines_color;

    uint64_t now = GetTickCount64();
    bool legitReady = (aim_legit && (now - aim_legit_enable_time >= 5000));
    bool neckReady = (aim_neck && (now - aim_neck_enable_time >= 5000));

    if (esp_started && active_functions) {
        opts.boxes = esp_enabled && esp_box;
        opts.cornerBoxes = esp_enabled && esp_box && (box_style_idx == 1);
        opts.health = esp_enabled && esp_health_bar;
        opts.lines = esp_enabled && esp_snap_lines;
        opts.distance = esp_enabled && esp_distance;
        opts.names = esp_enabled && esp_name;
        opts.skeleton = esp_enabled && esp_skeleton;
        chams_active = opts.chams;

        cfg.noRecoil = no_recoil;
        cfg.noHitDelay = no_hit_delay;

        bool legitActive = (legitReady || neckReady || aim_assistance_enabled);
        bool memActive = (aimbot_mem_enabled || silent_aim);
        bool useMemoryProfile = (subtab_combat == 1) ? memActive : (!legitActive && memActive);

        if (!useMemoryProfile) {
            cfg.activeProfile = 0;
            cfg.legitEnabled = legitActive;

            if (neckReady) {
                cfg.legitBone = AimRegion::Head;
                cfg.legitEasyRelease = true;
            } else if (legitReady) {
                cfg.legitBone = AimRegion::Neck;
                cfg.legitEasyRelease = false;
            } else {
                cfg.legitBone = precision_aim_risk ? AimRegion::Head : AimRegion::Neck;
                cfg.legitEasyRelease = false;
            }

            static constexpr float kLegitDelays[] = { 0.0f, 10.0f, 25.0f, 50.0f };
            int safeDelayIdx = (delay_idx >= 0 && delay_idx < 4) ? delay_idx : 0;
            cfg.legitDelay = kLegitDelays[safeDelayIdx];

            cfg.legitMode = mode_idx;
            cfg.legitAimMode = aim_mode_idx;
            cfg.targetMode = (mode_idx == 2) ? AimTargetMode::Distance : AimTargetMode::Crosshair;
            cfg.legitFov = (mode_idx == 0) ? 450.0f : 65.0f;

            cfg.legitPrecision = (precision_aim_risk || precision_memory);
            cfg.legitPureLock = true;
            cfg.legitSmooth = 0.0f;
            cfg.legitFovCircle = (mode_idx == 1);

            cfg.highlightTarget = (aim_mode_idx == 0 || aim_mode_idx == 2);
            cfg.showSnapLine = (aim_mode_idx == 2);

            cfg.legitKey = aim_keybind;
            cfg.legitKeyMode = (aim_keybind != 0 && aim_keybind != VK_LBUTTON) ? AimKeyMode::Hold : AimKeyMode::AlwaysOn;
        } else {
            cfg.activeProfile = 1;
            cfg.memoryEnabled = memActive;
            cfg.targetMode = AimTargetMode::Crosshair;
            cfg.memoryBone = AimRegion::Head;
            cfg.memoryKey = 0;
            cfg.memoryKeyMode = AimKeyMode::AlwaysOn;

            if (aimbot_mem_enabled && silent_aim) {
                cfg.memoryFov = (mem_fov > silent_fov) ? mem_fov : silent_fov;
                cfg.memoryDistance = (mem_dist > silent_dist) ? mem_dist : silent_dist;
                cfg.memoryFovCircle = (mem_fov_circle || silent_fov_circle);
            } else if (aimbot_mem_enabled) {
                cfg.memoryFov = mem_fov;
                cfg.memoryDistance = mem_dist;
                cfg.memoryFovCircle = mem_fov_circle;
            } else {
                cfg.memoryFov = silent_fov;
                cfg.memoryDistance = silent_dist;
                cfg.memoryFovCircle = silent_fov_circle;
            }

            cfg.memoryPureLock = aimbot_mem_enabled || (silent_aim && silent_head_trick) || precision_memory;
            cfg.memoryDynamic = false;
            cfg.silentMissChance = silent_aim && silent_miss_chance && !(aimbot_mem_enabled && mem_mode_idx == 1);
            cfg.legitPrecision = false;
            cfg.highlightTarget = true;
            cfg.showSnapLine = false;
        }
        cfg.SyncActive();
    } else {
        opts.boxes = false;
        opts.cornerBoxes = false;
        opts.health = false;
        opts.lines = false;
        opts.distance = false;
        opts.names = false;
        opts.skeleton = false;
        opts.chams = false;
        chams_active = false;
        opts.headDot = false;
        opts.enemyWarning = false;
        opts.aliveCount = false;

        cfg.enabled = false;
        cfg.legitEnabled = false;
        cfg.memoryEnabled = false;
        cfg.noRecoil = false;
        cfg.noHitDelay = false;
        cfg.SyncActive();
    }
}

bool Menu::IsMouseOver(const POINT& pt) const {
    if (pt.x >= menu_pos.x && pt.x <= (menu_pos.x + menu_size.x) &&
        pt.y >= menu_pos.y && pt.y <= (menu_pos.y + menu_size.y)) {
        return true;
    }
    if (Widgets::IsActiveComboOpen()) {
        ImRect cb = Widgets::GetActiveComboRect();
        if (pt.x >= cb.Min.x && pt.x <= cb.Max.x && pt.y >= cb.Min.y && pt.y <= cb.Max.y) {
            return true;
        }
    }
    return false;
}
