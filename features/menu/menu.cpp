#include "menu.h"
#include "../../dependencies/data/img/vis_preview.hpp"
#include "../../dependencies/data/img/vis_preview_ent.hpp"
#include "../../dependencies/data/img/icon_preview.hpp"
#include "../lua/lua.h"
#include "../../utils/texture.hpp"
#include <shellapi.h>
#include "zero_audio.h"
#include "zero_icons.h"
#include "zero_glass.h"
#include <memory>

namespace {
    constexpr const char* tabs[6] = { "Aimbot", "Visuals", "Miscellaneous", "Lua", "Configurations", "Lists" };
    std::unique_ptr<scuni_esp::MenuAudio> zero_audio;
    bool audio_open = false;
    bool toggle_sound_played = false;
    ImGuiID previous_hover = 0, previous_active = 0;
    ULONGLONG last_hover_sound = 0;
    void sound(scuni_esp::MenuSound value) {
        if (settings::menu::styles::play_sfx != 0.f && zero_audio) zero_audio->play(value);
    }

    constexpr float dpi_scales_num[] = { 0.85f, 1.f, 1.25f, 1.5f, 1.75f, 2.f };
    constexpr float checkboxSizeEx = 16.f;

    int curtab = 0;
    int active_tab = 0;
    int page = 0;
    float tab_alpha = 0.f;
    float anim_text = 0.f;
    float menu_open_alpha = 0.f;

    std::unordered_map<const char*, std::pair<int, ImVec2>> child_labels;
    std::unordered_map<std::string, IDirect3DTexture9*> textures;

    int selected_script = -1;
    std::string lua_dir = xorstr("C:/xryak/lua/");
    std::vector<std::string> scripts = utilities::get_files_from_folder(lua_dir, "", xorstr(".lua"));

    std::string cfg_dir = xorstr("C:/xryak/configs/");
    std::vector<std::string> configs = utilities::get_files_from_folder(cfg_dir, "", xorstr(".ftg"));

    constexpr const char* chams_types[] = { "Normal", "Metal", "Wireframe", "Flat" };

    bool img_cached = false;

}

void add_child_label(ImVec2 child_pos, const char* label, int tab) {
    ImVec2 label_size = ImGui::CalcTextSize(label);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + label_size.y / 2);

    ImVec2 windowPos = ImGui::GetWindowPos();
    ImVec2 relativePos = ImVec2(child_pos.x - windowPos.x, child_pos.y - windowPos.y);
    child_labels[label] = { tab, relativePos };
}

void draw_over_items() {
    ImVec2 windowPos = ImGui::GetWindowPos();

    for (const auto& [label, data] : child_labels) {
        if (data.first == curtab) {
            ImVec2 pos = ImVec2(windowPos.x + data.second.x, windowPos.y + data.second.y);
            ImVec2 label_size = ImGui::CalcTextSize(label);
            ImGui::GetWindowDrawList()->AddText(ImVec2(pos.x, pos.y - label_size.y), ImGui::GetColorU32(ImGuiCol_Text), label);
        }
    }
}
void imgui_hotkey(const char* label, hotkey_t* hk, const ImVec2& size_arg = ImVec2(0, 0)) {
    if (!ImGui::BeginPopupContextItem(label)) return;

    ImGui::Text(xorstr("Bind key:"));

    static bool waitingForKey = false;
    static int delayCounter = 0;

    if (!waitingForKey) {
        auto needKeyName = ImGui::GetKeyName(hk->key);
        if (ImGui::Button(needKeyName, ImVec2(max(ImGui::CalcTextSize(needKeyName).x, size_arg.x), size_arg.y))) {
            waitingForKey = true;
            delayCounter = 0;
        }
    } else {
        ImGui::Button(xorstr("..."), size_arg);

        if (++delayCounter > 3) {
            for (int i = ImGuiKey_NamedKey_BEGIN; i < ImGuiKey_NamedKey_END; i++) {
                ImGuiKey curKey = static_cast<ImGuiKey>(i);
                if (ImGui::IsKeyDown(curKey)) {
                    hk->key = (curKey == ImGuiKey_Escape) ? ImGuiKey_None : curKey;
                    waitingForKey = false;
                    delayCounter = 0;
                    break;
                }
            }
        }
    }

    ImGui::Spacing();
    ImGui::Text(xorstr("Active state:"));

    if (ImGui::Selectable(xorstr("Always on"), hk->type == hotkey_t::always_on))
        hk->type = hotkey_t::always_on;

    if (ImGui::Selectable(xorstr("Hold"), hk->type == hotkey_t::hold))
        hk->type = hotkey_t::hold;

    if (ImGui::Selectable(xorstr("Toggle"), hk->type == hotkey_t::toggle))
        hk->type = hotkey_t::toggle;

    if (ImGui::Selectable(xorstr("Force disable"), hk->type == hotkey_t::force_disable))
        hk->type = hotkey_t::force_disable;

    ImGui::End();
}

void imgui_vispos(const char* label, visual_t* vis, const ImVec2& size_arg = ImVec2(0, 0)) {
    if (!ImGui::BeginPopupContextItem(label)) return;

    ImGui::Text(xorstr("Position:"));

    if (ImGui::Selectable(xorstr("Left"), vis->pos == visual_t::left))
        vis->pos = visual_t::left;

    if (ImGui::Selectable(xorstr("Top"), vis->pos == visual_t::top))
        vis->pos = visual_t::top;

    if (ImGui::Selectable(xorstr("Right"), vis->pos == visual_t::right))
        vis->pos = visual_t::right;

    if (ImGui::Selectable(xorstr("Bottom"), vis->pos == visual_t::bottom))
        vis->pos = visual_t::bottom;

    ImGui::Checkbox(xorstr("Outline"), &vis->outlined);
    ImGui::Checkbox(xorstr("Team Color"), &vis->team_col);

    ImGui::End();
}

namespace {
struct TabTransition { ImGuiID selected=0; float progress=0; };
std::unordered_map<ImGuiID,TabTransition> tab_transitions;
bool begin_animated_tab(const char* label) {
    if(!ImGui::BeginTabItem(label)) return false;
    const auto* bar=ImGui::GetCurrentContext()->CurrentTabBar;
    auto& transition=tab_transitions[bar->ID];
    if(transition.selected!=bar->SelectedTabId) {
        transition.selected=bar->SelectedTabId; transition.progress=0.f;
    }
    transition.progress=(std::min)(1.f,transition.progress+ImGui::GetIO().DeltaTime/.16f);
    const float t=transition.progress;
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*(.2f+.8f*t*t*(3-2*t)));
    return true;
}
void end_animated_tab() { ImGui::PopStyleVar(); ImGui::EndTabItem(); }
}

bool zero_toggle(const char* label, bool* value, ImVec2 requested = ImVec2(0,0)) {
    ImGui::PushID(label);
    const auto pos=ImGui::GetCursorScreenPos();
    const float available=ImGui::GetContentRegionAvail().x;
    const float width=(std::max)(32.f,requested.x>0?(std::min)(requested.x,available):available);
    const float height=28.f;
    const bool pressed=ImGui::InvisibleButton("##toggle",{width,height});
    if(pressed) { *value=!*value; toggle_sound_played=true; sound(*value?scuni_esp::MenuSound::On:scuni_esp::MenuSound::Off); }
    auto* draw=ImGui::GetWindowDrawList();
    if(ImGui::IsItemHovered()) draw->AddRectFilled(pos,{pos.x+width,pos.y+height},IM_COL32(0,0,0,28),7);
    draw->AddLine({pos.x+4,pos.y+height},{pos.x+width-4,pos.y+height},IM_COL32(255,255,255,16));
    const auto end=ImGui::FindRenderedTextEnd(label);
    if(end!=label) {
        draw->PushClipRect(pos,{pos.x+width-42,pos.y+height},true);
        draw->AddText({pos.x+8,pos.y+5},IM_COL32(218,221,230,255),label,end);
        draw->PopClipRect();
    }
    auto* storage=ImGui::GetStateStorage(); const auto id=ImGui::GetID("position");
    float t=storage->GetFloat(id,*value?1.f:0.f);
    t+=((*value?1.f:0.f)-t)*(1-std::exp(-ImGui::GetIO().DeltaTime*18)); storage->SetFloat(id,t);
    const float x=pos.x+width-38,y=pos.y+5;
    draw->AddRectFilled({x,y},{x+32,y+18},*value?IM_COL32(72,151,177,225):IM_COL32(55,60,72,190),9);
    draw->AddCircleFilled({x+9+14*t,y+9},6.7f,IM_COL32(247,249,252,255));
    ImGui::PopID(); return pressed;
}

bool zero_settings_button(const char* id, ImVec2 size) {
    const auto pos=ImGui::GetCursorScreenPos();
    const bool pressed=ImGui::InvisibleButton(id,size);
    auto* draw=ImGui::GetWindowDrawList();
    draw->AddRectFilled(pos,{pos.x+size.x,pos.y+size.y},ImGui::GetColorU32(ImGui::IsItemHovered()?ImGuiCol_ButtonHovered:ImGuiCol_Button),6);
    const ImVec2 centre{pos.x+size.x*.5f,pos.y+size.y*.5f};
    const auto ink=ImGui::GetColorU32(ImGuiCol_Text);
    zero_menu::drawIcon(draw,ICON_FA_COG,centre,14.f,ink);
    return pressed;
}

void imgui_checkbox_bind(const char* icon, const char* label, bool* v, hotkey_t* k_v, float width) {
    constexpr float check_size = 24.f;
    constexpr float spacing = 5.f;
    constexpr float right_margin = 8.f;

    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_Text));
    ImGui::Text(label);
    ImGui::PopStyleColor();
    ImGui::SameLine();

    float avail_width = ImGui::GetContentRegionAvail().x;
    float elements_width = check_size + 36.f + spacing;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail_width - elements_width - right_margin);

    ImGui::PushFont(fonts::font_icon);
    bool onclick = zero_settings_button(icon, ImVec2(check_size, check_size));
    ImGui::PopFont();

    ImGui::SameLine(0, spacing);
    zero_toggle(("##switch_" + std::string(label)).c_str(), v, ImVec2(36, 24));

    if (onclick) {
        ImGui::OpenPopup(("bind_" + std::string(label)).c_str());
    }

    imgui_hotkey(("bind_" + std::string(label)).c_str(), k_v, ImVec2(check_size * 3, check_size));
}

void imgui_checkbox_col(const char* label, bool* v, float* col, float width) {
    float check_size = checkboxSizeEx * dpi_scales_num[settings::miscellaneous::dpi_scale];
    constexpr float spacing = 5.f;
    constexpr float right_margin = 8.f;

    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_Text));
    ImGui::Text(label);
    ImGui::PopStyleColor();
    ImGui::SameLine();

    float avail_width = ImGui::GetContentRegionAvail().x;
    float elements_width = check_size + 36.f + spacing;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail_width - elements_width - right_margin);

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2,2));
    ImGui::ColorEdit4(("##" + std::string(label)).c_str(), col, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    ImGui::PopStyleVar();

    ImGui::SameLine(0, spacing);
    zero_toggle(("##switch_" + std::string(label)).c_str(), v, ImVec2(36, 24));
}

void imgui_checkbox_col_vis(const char* icon, const char* label, float* col, visual_t* vis, float width) {
    constexpr float check_size = 24.f;
    constexpr float spacing = 5.f;
    constexpr float right_margin = 8.f;

    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_Text));
    ImGui::Text(label);
    ImGui::PopStyleColor();
    ImGui::SameLine();

    float avail_width = ImGui::GetContentRegionAvail().x;
    float elements_width = check_size * 2 + 36.f + spacing * 2;
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail_width - elements_width - right_margin);

    ImGui::PushFont(fonts::font_icon);
    bool onclick = zero_settings_button(icon, ImVec2(check_size, check_size));
    ImGui::PopFont();

    ImGui::SameLine(0, spacing);

    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2,2));
    ImGui::ColorEdit4(("##color_" + std::string(label)).c_str(), col, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
    ImGui::PopStyleVar();

    ImGui::SameLine(0, spacing);
    zero_toggle(("##switch_" + std::string(label)).c_str(), &vis->enabled, ImVec2(36, 24));

    if (onclick) {
        ImGui::OpenPopup(("vis_" + std::string(label)).c_str());
    }

    imgui_vispos(("vis_" + std::string(label)).c_str(), vis, ImVec2(check_size * 3, check_size));
}

void imgui_cacheImage(IDirect3DDevice9* device, std::string textureID, const unsigned char* image_data, size_t image_size) {
    textures[textureID] = LoadTextureFromMemory(device, image_data, image_size);
}

void imgui_drawimage(std::string textureID, ImVec2 size) {
    if (!textures[textureID]) {
        ImGui::Text(xorstr("No texture"));
        return;
    }
    ImGui::Image((ImTextureID)(intptr_t)textures[textureID], size);
}

ImVec4 col_to_imvec4(float* col) {
    return ImVec4(col[0], col[1], col[2], col[3]);
}

void imgui_render_prev_text(box_t box, const char* text, float color[4], int pos, float& offset_l, float& offset_t, float& offset_r, float& offset_b) {
    if (!text || !strcmp(text, "")) return;

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 size = ImGui::CalcTextSize(text);
    ImU32 col = ImGui::GetColorU32(ImVec4(color[0], color[1], color[2], color[3]));

    switch (pos) {
        case 0: // Left
            draw_list->AddText(ImVec2(box.left - size.x, box.bottom + offset_l), col, text);
            offset_l += size.y + 1;
            break;
        case 1: // Top
            draw_list->AddText(ImVec2((box.left + (box.right - box.left) / 2.f) - (size.x / 2.f), box.bottom - size.y - offset_t), col, text);
            offset_t += size.y + 1;
            break;
        case 2: // Right
            draw_list->AddText(ImVec2(box.right, box.bottom + offset_r), col, text);
            offset_r += size.y + 1;
            break;
        case 3: // Bottom
            draw_list->AddText(ImVec2((box.left + (box.right - box.left) / 2.f) - (size.x / 2.f), box.top + offset_b), col, text);
            offset_b += size.y + 1;
            break;
    }
}

void imgui_bind_button(const char* label, hotkey_t* hk, const ImVec2& size_arg = ImVec2(0, 0)) {
    static bool waitingForKey = false;
    static int delayCounter = 0;
    static hotkey_t* current_hk = nullptr;

    if (current_hk != hk && waitingForKey) {
        waitingForKey = false;
        delayCounter = 0;
        current_hk = nullptr;
    }

    std::string button_label = (!waitingForKey || current_hk != hk)
        ? (hk->key == ImGuiKey_None ? xorstr("None") : ImGui::GetKeyName(hk->key))
        : xorstr("...");

    if (ImGui::Button(button_label.c_str(), size_arg)) {
        waitingForKey = true;
        delayCounter = 0;
        current_hk = hk;
    }

    if (waitingForKey && current_hk == hk && ++delayCounter > 3) {
        for (int i = ImGuiKey_NamedKey_BEGIN; i < ImGuiKey_NamedKey_END; i++) {
            ImGuiKey curKey = static_cast<ImGuiKey>(i);
            if (ImGui::IsKeyDown(curKey)) {
                hk->key = (curKey == ImGuiKey_Escape) ? ImGuiKey_None : curKey;
                waitingForKey = false;
                delayCounter = 0;
                current_hk = nullptr;
                break;
            }
        }
    }
}

void display_vis_preview(ImVec2 pos, ImVec2 size) {
    ImGui::PushFont(fonts::esp_font);
    const float check_size = 0.f;

    box_t box = {
        pos.x,
        pos.y + size.y,
        pos.x + size.x,
        pos.y + check_size
    };

    if (settings::visuals::esp::players::box) {
        ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::visuals::esp::players::colors::box));
        ImGui::GetWindowDrawList()->AddRect(ImVec2(box.left, box.top), ImVec2(box.right, box.bottom), ImGui::GetColorU32(ImGuiCol_Text), 0.f, 0.f, 1.f);
        ImGui::PopStyleColor();
    }

    float o_l = 0.f, o_t = 0.f, o_r = 0.f, o_b = 0.f;

    if (settings::visuals::esp::players::health_bar) {
        ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::menu::colors::window_bg));
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(pos.x - settings::menu::styles::margin * 0.75f * settings::visuals::esp::players::health_bar_thick, pos.y + check_size),
            ImVec2(pos.x - settings::menu::styles::margin * 0.25f * settings::visuals::esp::players::health_bar_thick, pos.y + size.y),
            ImGui::GetColorU32(ImGuiCol_Text)
        );
        ImGui::PopStyleColor();

        ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::visuals::esp::players::colors::health_bar));
        ImGui::GetWindowDrawList()->AddRectFilled(
            ImVec2(pos.x - settings::menu::styles::margin * 0.75f * settings::visuals::esp::players::health_bar_thick, pos.y + check_size + size.y * 0.41f),
            ImVec2(pos.x - settings::menu::styles::margin * 0.25f * settings::visuals::esp::players::health_bar_thick, pos.y + size.y),
            ImGui::GetColorU32(ImGuiCol_Text)
        );
        ImGui::PopStyleColor();
        box.left = pos.x - settings::menu::styles::margin * 0.75f * settings::visuals::esp::players::health_bar_thick;
    }

    if (settings::visuals::esp::players::name.enabled) {
        imgui_render_prev_text(box, xorstr("Zero"), settings::visuals::esp::players::colors::name, settings::visuals::esp::players::name.pos, o_l, o_t, o_r, o_b);
    }

    if (settings::visuals::esp::players::health_text.enabled) {
        imgui_render_prev_text(box, xorstr("59hp"), settings::visuals::esp::players::colors::health_text, settings::visuals::esp::players::health_text.pos, o_l, o_t, o_r, o_b);
    }

    if (settings::visuals::esp::players::armor.enabled) {
        imgui_render_prev_text(box, xorstr("40ar"), settings::visuals::esp::players::colors::armor, settings::visuals::esp::players::armor.pos, o_l, o_t, o_r, o_b);
    }

    if (settings::visuals::esp::players::weapon_name.enabled) {
        imgui_render_prev_text(box, xorstr("pickaxe"), settings::visuals::esp::players::colors::weapon_name, settings::visuals::esp::players::weapon_name.pos, o_l, o_t, o_r, o_b);
    }

    if (settings::visuals::esp::players::user_group.enabled) {
        imgui_render_prev_text(box, xorstr("user"), settings::visuals::esp::players::colors::user_group, settings::visuals::esp::players::user_group.pos, o_l, o_t, o_r, o_b);
    }

    if (settings::visuals::esp::players::rp_team.enabled) {
        imgui_render_prev_text(box, xorstr("miner"), settings::visuals::esp::players::colors::rp_team, settings::visuals::esp::players::rp_team.pos, o_l, o_t, o_r, o_b);
    }

    if (settings::visuals::esp::players::distance.enabled) {
        imgui_render_prev_text(box, xorstr("100m"), settings::visuals::esp::players::colors::distance, settings::visuals::esp::players::distance.pos, o_l, o_t, o_r, o_b);
    }

    if (settings::visuals::esp::players::skeleton.enabled) {
        ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::visuals::esp::players::colors::skeleton));
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImU32 col = ImGui::GetColorU32(ImGuiCol_Text);

        const auto joint=[&](unsigned index) {
            return ImVec2(pos.x+(vis_preview_asset::joints[index][0]-vis_preview_asset::left)
                               /(vis_preview_asset::right-vis_preview_asset::left)*size.x,
                          pos.y+(vis_preview_asset::joints[index][1]-vis_preview_asset::top)
                               /(vis_preview_asset::bottom-vis_preview_asset::top)*size.y);
        };
        for(const auto& link:vis_preview_asset::links) {
            dl->AddLine(joint(link[0]),joint(link[1]),IM_COL32(0,0,0,150),3.f);
            dl->AddLine(joint(link[0]),joint(link[1]),col,1.3f);
        }
        const ImVec2 head=joint(0);
        const float head_half=size.y*54.f/(vis_preview_asset::bottom-vis_preview_asset::top);
        dl->AddRect(ImVec2(head.x-head_half,head.y-head_half),
                    ImVec2(head.x+head_half,head.y+head_half),col,0.f,0,1.3f);

        ImGui::PopStyleColor();
    }
    ImGui::PopFont();
}

void display_vis_preview_ent(ImVec2 pos, ImVec2 size) {
    ImGui::PushFont(fonts::esp_font);
    float check_size = checkboxSizeEx * dpi_scales_num[settings::miscellaneous::dpi_scale];

    if (settings::visuals::esp::entity::name) {
        ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::visuals::esp::entity::colors::name));
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(pos.x + size.x / 2 - ImGui::CalcTextSize("Printer").x / 2, pos.y),
            ImGui::GetColorU32(ImGuiCol_Text),
            "Printer"
        );
        ImGui::PopStyleColor();
    }

    if (settings::visuals::esp::entity::box) {
        ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::visuals::esp::entity::colors::box));
        ImGui::GetWindowDrawList()->AddRect(
            ImVec2(pos.x, pos.y + check_size),
            ImVec2(pos.x + size.x, pos.y + size.y),
            ImGui::GetColorU32(ImGuiCol_Text), 0.f, 0.f, 1.f
        );
        ImGui::PopStyleColor();
    }

    if (settings::visuals::esp::entity::health) {
        if (settings::visuals::esp::entity::health_bar) {
            ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::menu::colors::window_bg));
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImVec2(pos.x - settings::menu::styles::margin * 0.75f, pos.y + check_size),
                ImVec2(pos.x - settings::menu::styles::margin * 0.25f, pos.y + size.y),
                ImGui::GetColorU32(ImGuiCol_Text)
            );
            ImGui::PopStyleColor();

            ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::visuals::esp::entity::colors::health));
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImVec2(pos.x - settings::menu::styles::margin * 0.75f, pos.y + check_size + size.y * 0.2f),
                ImVec2(pos.x - settings::menu::styles::margin * 0.25f, pos.y + size.y),
                ImGui::GetColorU32(ImGuiCol_Text)
            );
            ImGui::PopStyleColor();
        }

        if (settings::visuals::esp::entity::health_text) {
            ImGui::PushStyleColor(ImGuiCol_Text, col_to_imvec4(settings::visuals::esp::entity::colors::health));
            float offset_x = settings::visuals::esp::entity::health_bar
                ? settings::menu::styles::margin
                : settings::menu::styles::margin * 0.25f;
            ImGui::GetWindowDrawList()->AddText(
                ImVec2(pos.x - ImGui::CalcTextSize("80").x - offset_x, pos.y + ImGui::CalcTextSize("80").y),
                ImGui::GetColorU32(ImGuiCol_Text),
                "80"
            );
            ImGui::PopStyleColor();
        }
    }
    ImGui::PopFont();
}

void menu::release_device_objects() { zero_menu::release_backdrop(); }
void menu::shutdown() { release_device_objects(); zero_audio.reset(); }

void menu::render(IDirect3DDevice9* device) {
    // Синхронизируем с ESC меню игры
    if (interfaces::engine->is_in_game()) {
        static bool was_menu_opened = false;

        // Если меню софта открылось - открываем ESC меню игры
        if (settings::menu::opened && !was_menu_opened) {
            interfaces::engine->client_cmd_unrestricted("gameui_activate");
        }
        // Если меню софта закрылось - закрываем ESC меню игры
        else if (!settings::menu::opened && was_menu_opened) {
            interfaces::engine->client_cmd_unrestricted("gameui_hide");
        }

        was_menu_opened = settings::menu::opened;
    }

    if (!img_cached) {
        imgui_cacheImage(device, "shaxter_image", visPreview, visPreviewSize);
        imgui_cacheImage(device, "printer_image", visPreviewEnt, visPreviewEntSize);
        imgui_cacheImage(device, "logo_image", iconPreview, iconPreviewSize);
        img_cached = true;
    }

    toggle_sound_played = false;
    if (!zero_audio) zero_audio = std::make_unique<scuni_esp::MenuAudio>();
    if (audio_open != settings::menu::opened) {
        sound(settings::menu::opened ? scuni_esp::MenuSound::Open : scuni_esp::MenuSound::Close);
        audio_open=settings::menu::opened;
    }
    ImGuiIO& io=ImGui::GetIO();
    ImGuiStyle& style=ImGui::GetStyle();
    static float openness=0.f;
    const float dt=(std::min)(io.DeltaTime,.05f);
    openness=std::clamp(openness+(settings::menu::opened?dt/.28f:-dt/.18f),0.f,1.f);
    menu_open_alpha=openness*openness*(3.f-2.f*openness);
    if(openness<=0.f&&!settings::menu::opened) { zero_menu::release_backdrop(); return; }
    static ULONGLONG backdrop_updated=0;
    const auto backdrop_now=GetTickCount64();
    if(!zero_menu::backdrop || backdrop_now-backdrop_updated>=66) {
        zero_menu::capture(device); backdrop_updated=backdrop_now;
    }
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,menu_open_alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0,0));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(10,7));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(8,8));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 28.f);
    ImGui::PushStyleVar(ImGuiStyleVar_TabBarBorderSize, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_TabRounding, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, settings::menu::styles::rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.f);
    ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding, settings::menu::styles::rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, settings::menu::styles::scroll_width);
    ImGui::PushStyleVar(ImGuiStyleVar_PlaySfx, 0.f);
    ImGui::PushStyleVar(ImGuiStyleVar_AnimSpeed, settings::menu::styles::anim_speed);

    const ImVec4 colors[] = {
        {0,0,0,0}, {.063f,.086f,.125f,.97f}, {.86f,.88f,.91f,1}, {.957f,.973f,.984f,1},
        {.47f,.85f,.96f,.15f}, {0,0,0,.12f}, {0,0,0,0}, {0,0,0,0}, {0,0,0,0},
        {1,1,1,.18f}, {1,1,1,.08f}, {.18f,.21f,.25f,.55f}, {.23f,.28f,.33f,.65f}, {.19f,.30f,.36f,.75f},
        {.51f,.87f,.98f,1}, {0,0,0,.12f}, {0,0,0,.20f}, {0,0,0,.15f},
        {.85f,.90f,.93f,.45f}, {.90f,.95f,.97f,.65f}, {0,0,0,.12f}, {0,0,0,.2f},
        {1,1,1,.04f}, {0,0,0,0}, {1,1,1,.12f}, {1,1,1,.22f}, {1,1,1,.32f}
    };

    const ImGuiCol_ color_ids[] = {
        ImGuiCol_WindowBg, ImGuiCol_PopupBg, ImGuiCol_TextDisabled, ImGuiCol_Text,
        ImGuiCol_TabSelected, ImGuiCol_TabHovered, ImGuiCol_TabDimmed, ImGuiCol_TabDimmedSelected,
        ImGuiCol_Tab, ImGuiCol_Border, ImGuiCol_Separator, ImGuiCol_Button,
        ImGuiCol_ButtonHovered, ImGuiCol_ButtonActive, ImGuiCol_CheckMark, ImGuiCol_FrameBg,
        ImGuiCol_FrameBgActive, ImGuiCol_FrameBgHovered, ImGuiCol_SliderGrab, ImGuiCol_SliderGrabActive,
        ImGuiCol_HeaderHovered, ImGuiCol_HeaderActive, ImGuiCol_Header, ImGuiCol_ScrollbarBg,
        ImGuiCol_ScrollbarGrab, ImGuiCol_ScrollbarGrabHovered, ImGuiCol_ScrollbarGrabActive
    };

    for (int i = 0; i < 27; i++) {
        ImGui::PushStyleColor(color_ids[i], colors[i]);
    }

    tab_alpha = ImLerp(tab_alpha, (page == active_tab) ? 1.f : 0.f, 1.f-std::exp(-24.f*io.DeltaTime));
    if (tab_alpha < 0.01f) {
        active_tab = page;
    }

    const float scale = (std::max)(1.f, ImGui_ImplWin32_GetDpiScaleForHwnd(interfaces::window));
    const ImVec2 winSize{(std::min)(io.DisplaySize.x-16*scale,1280*scale),
                         (std::min)(io.DisplaySize.y-16*scale,720*scale)};
    const float navWidth=236*scale, contentX=navWidth+28*scale;
    ImGui::SetNextWindowPos({(io.DisplaySize.x-winSize.x)*.5f,(io.DisplaySize.y-winSize.y)*.5f});
    ImGui::SetNextWindowSize(winSize);
    ImGui::PushFont(fonts::josefin_sans_regular);
    ImGui::Begin(xorstr("Zero###zero_glass_menu"), nullptr,
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    auto* menuRoot=ImGui::GetCurrentWindow();
    ImGui::BeginDisabled(!settings::menu::opened);
    const ImVec2 p=ImGui::GetWindowPos();
    auto* shell=ImGui::GetWindowDrawList();
    zero_menu::shell(shell,p,winSize,scale);
    shell->AddLine({p.x+navWidth,p.y+18*scale},{p.x+navWidth,p.y+winSize.y-18*scale},IM_COL32(255,255,255,20));
    ImGui::SetCursorPos({18*scale,18*scale});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,10*scale);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,scale);
    ImGui::Button("ZEROSOLUTION",{200*scale,36*scale});
    ImGui::PopStyleVar(2);
    shell->AddText(ImGui::GetFont(),10*scale,{p.x+22*scale,p.y+78*scale},IM_COL32(244,248,251,107),"V I S U A L S");
    const float navTop=106*scale;
    const float rowH=(std::min)(42*scale,(winSize.y-200*scale)/11);
    static float navigationFade[6]{};
    for(int i=0;i<6;++i) {
        ImGui::PushID(i);
        ImGui::SetCursorPos({18*scale,navTop+i*rowH});
        const auto pos=ImGui::GetCursorScreenPos();
        const ImVec2 end{pos.x+200*scale,pos.y+rowH-4*scale};
        if(ImGui::InvisibleButton("##section",{200*scale,rowH-4*scale}))page=i;
        const bool selected=page==i,hovered=ImGui::IsItemHovered();
        navigationFade[i]+=((selected?1.f:0.f)-navigationFade[i])*(std::min)(1.f,io.DeltaTime/.12f);
        if(navigationFade[i]>.01f) {
            shell->AddRectFilled(pos,end,IM_COL32(119,218,245,int(38*navigationFade[i])),10*scale);
            shell->AddRect(pos,end,IM_COL32(119,218,245,int(76*navigationFade[i])),10*scale);
        }
        if(hovered&&!selected)shell->AddRectFilled(pos,end,IM_COL32(0,0,0,28),10*scale);
        const ImU32 ink=selected?IM_COL32(131,223,249,255):IM_COL32(244,248,251,184);
        const ImVec2 centre{pos.x+22*scale,(pos.y+end.y)*.5f};
        const int icons[]{11,12,0,13,14,15};
        zero_menu::navigationIcon(shell,icons[i],centre,18*scale,ink);
        const auto text=ImGui::CalcTextSize(tabs[i]);
        shell->AddText({pos.x+40*scale,centre.y-text.y*.5f},selected?IM_COL32(244,248,251,255):IM_COL32(244,248,251,184),tabs[i]);
        ImGui::PopID();
    }
    const ImVec2 mode{p.x+18*scale,p.y+winSize.y-78*scale};
    shell->AddRectFilled(mode,{mode.x+200*scale,mode.y+60*scale},IM_COL32(255,255,255,10),12*scale);
    shell->AddRect(mode,{mode.x+200*scale,mode.y+60*scale},IM_COL32(255,255,255,23),12*scale);
    shell->AddCircleFilled({mode.x+18*scale,mode.y+22*scale},4*scale,IM_COL32(131,223,249,255));
    shell->AddText({mode.x+32*scale,mode.y+12*scale},IM_COL32(244,248,251,255),"Normal mode");
    shell->AddText(ImGui::GetFont(),12*scale,{mode.x+16*scale,mode.y+37*scale},IM_COL32(244,248,251,128),"Insert: menu");
    shell->AddText(fonts::josefin_sans_header,30*scale,{p.x+contentX,p.y+26*scale},IM_COL32(244,248,251,255),tabs[page]);
    ImGui::SetCursorPos({contentX,82*scale});
    ImGui::TextUnformatted("Settings are applied immediately.");
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,tab_alpha);
    ImGui::SetCursorPos({contentX,112*scale});
    ImGui::BeginChild(xorstr("zero_main"),{winSize.x-contentX-28*scale,winSize.y-136*scale},ImGuiChildFlags_None,ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    const float contentWidth=winSize.x-contentX-28*scale;
    float row_width=(contentWidth-2*settings::menu::styles::margin)/3;
    float row_height=winSize.y-180*scale;
    float vis_small_h=row_height/5-settings::menu::styles::margin*2;
    ImVec2 checkboxSize{row_width-settings::menu::styles::margin*2,checkboxSizeEx*scale};
    float check_size=checkboxSizeEx*scale;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(1,1,1,0.04f));

    if (active_tab == 0) { // AIMBOT
        if (ImGui::BeginTabBar(xorstr("aim_tabbar"), ImGuiTabBarFlags_FittingPolicyScroll | ImGuiTabBarFlags_NoTabListScrollingButtons))
        {
            if (begin_animated_tab(xorstr("Aimbot")))
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                ImGui::BeginChild(xorstr("aim_row_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("GENERAL"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "GENERAL", active_tab);
                imgui_checkbox_bind(ICON_FA_COG, xorstr("Enable"), &settings::aimbot::globals::enable, &settings::aimbot::globals::hotkey, row_width);
                zero_toggle(xorstr("Silent"), &settings::aimbot::globals::silent, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Automatic fire"), &settings::aimbot::globals::automatic_fire, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Auto-wall"), &settings::aimbot::globals::penetrate_walls, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::SliderFloat(xorstr("FOV"), &settings::aimbot::globals::fov, 0.f, 180.f, "%.1f", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                const char* hit_bones[] = { "Head","Chest","Stomach","Hitscan" };

                ImGui::TextColored(ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]), xorstr("Hitboxes"));
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
                ImGui::Combo("##Hitboxes", &settings::aimbot::globals::hitbox, hit_bones, 4);

                const char* priority[] = { "FOV","Distance","Health" };

                ImGui::TextColored(ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]), xorstr("Priority"));
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
                ImGui::Combo("##Priority", &settings::aimbot::globals::priority, priority, 3);


                ImGui::EndChild();

                ImGui::SameLine(row_width + settings::menu::styles::margin);

                ImGui::BeginChild(xorstr("aim_row_2"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("ACCURACY"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "ACCURACY", active_tab);
                zero_toggle(xorstr("No spread"), &settings::aimbot::accuracy::predict_spread, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("No recoil"), &settings::aimbot::accuracy::disable_recoil, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("No lua recoil"), &settings::aimbot::accuracy::disable_visual_recoil, ImVec2(row_width - 30, checkboxSizeEx));

                ImGui::SliderFloat(xorstr("Backtrack"), &settings::aimbot::accuracy::backtrack, 0.f, 1.f, xorstr("%.3f s"), ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                ImGui::SliderFloat(xorstr("Smooth"), &settings::aimbot::accuracy::smooth, 0.f, 20.f, xorstr("%.1f"), ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(settings::menu::colors::selection[0],settings::menu::colors::selection[1],settings::menu::colors::selection[2],1.f),"MULTIPOINT");
                zero_toggle("Multipoint", &settings::aimbot::multipoint::enable, ImVec2(row_width-30,checkboxSizeEx));
                if(ImGui::IsItemHovered()) ImGui::SetTooltip("Check extra points inside the selected hitboxes when their centers are blocked.");
                if(settings::aimbot::multipoint::enable)
                    ImGui::SliderFloat("Point scale", &settings::aimbot::multipoint::scale,0.f,95.f,"%.0f%%",ImGuiSliderFlags_AlwaysClamp);
                ImGui::EndChild();

                ImGui::SameLine((row_width + settings::menu::styles::margin) * 2);

                ImGui::BeginChild(xorstr("aim_row_3"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("EXTRA"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "EXTRA", active_tab);
                imgui_checkbox_col(xorstr("FOV circle"), &settings::aimbot::visuals::fov, settings::aimbot::visuals::colors::fov, row_width);
                imgui_checkbox_col(xorstr("Snaplines"), &settings::aimbot::visuals::snaplines, settings::aimbot::visuals::colors::snaplines, row_width);
                ImGui::EndChild();

                ImGui::PopStyleVar();
                end_animated_tab();
            }
            if (begin_animated_tab(xorstr("Anti-Aim")))
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                ImGui::BeginChild(xorstr("aa_row_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("GENERAL"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "GENERAL", active_tab);
                imgui_checkbox_bind(ICON_FA_COG, xorstr("Enable"), &settings::antihit::fake_angles::enable, &settings::antihit::fake_angles::hotkey, row_width);
                zero_toggle(xorstr("Fake duck"), &settings::antihit::fake_angles::fake_duck, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Turn at target"), &settings::antihit::fake_angles::at_target, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Invert yaw"), &settings::antihit::fake_angles::invert_yaw, ImVec2(row_width - 30, checkboxSizeEx));
                const char* yaws[] = { "LBY" };
                ImGui::Combo(xorstr("Yaw"), &settings::antihit::fake_angles::yaw, yaws, 1);
                const char* pitches[] = { "Down", "Up" };
                ImGui::Combo(xorstr("Pitch"), &settings::antihit::fake_angles::pitch, pitches, 2);
                ImGui::EndChild();

                ImGui::SameLine(row_width + settings::menu::styles::margin);

                ImGui::BeginChild(xorstr("aa_row_2"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("FAKELAG"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "FAKELAG", active_tab);
                zero_toggle(xorstr("Enable"), &settings::antihit::fake_lags::enable, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::SliderInt(xorstr("Limit"), &settings::antihit::fake_lags::count, 1, 14, xorstr("%d"), ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                const char* fake_states[] = { "On Ground", "In Air", "On Move", "On Stand", "Always" };
                ImGui::Combo(xorstr("States"), &settings::antihit::fake_lags::method, fake_states, 5);
                ImGui::EndChild();

                ImGui::PopStyleVar();
                end_animated_tab();
            }
            ImGui::EndTabBar();
        }
    }
    else if (active_tab == 1) { // VISUALS
        if (ImGui::BeginTabBar(xorstr("vis_tabbar"), ImGuiTabBarFlags_None))
        {
            if (begin_animated_tab(xorstr("Local"))) {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                ImGui::BeginChild(xorstr("vis_sect_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("FOV CHANGER"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                zero_toggle(xorstr("FOV Changer"), &settings::visuals::world::fov_changer::enable, ImVec2(row_width - 30, checkboxSizeEx));
                if (settings::visuals::world::fov_changer::enable) {
                    ImGui::SliderFloat(xorstr("FOV"), &settings::visuals::world::fov_changer::value, 50.f, 179.f, "%.2f deg");
                }
                zero_toggle(xorstr("Model FOV"), &settings::visuals::world::model_fov_changer::enable, ImVec2(row_width - 30, checkboxSizeEx));
                if (settings::visuals::world::model_fov_changer::enable) {
                    ImGui::SliderFloat(xorstr("FOV##1"), &settings::visuals::world::model_fov_changer::value, 50.f, 179.f, "%.2f deg");
                }
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(settings::menu::colors::selection[0],settings::menu::colors::selection[1],settings::menu::colors::selection[2],1.f),"BULLET TRACERS");
                ImGui::BeginDisabled(!bullet_tracers::available());
                imgui_checkbox_col("Bullet tracers", &settings::visuals::world::bullet_tracers::enable,settings::visuals::world::bullet_tracers::color,row_width);
                if(settings::visuals::world::bullet_tracers::enable)
                {
                    zero_toggle("Other players", &settings::visuals::world::bullet_tracers::other_players,ImVec2(row_width-30,checkboxSizeEx));
                    ImGui::SliderFloat("Tracer duration", &settings::visuals::world::bullet_tracers::duration,.1f,5.f,"%.1f s",ImGuiSliderFlags_AlwaysClamp);
                    ImGui::SliderFloat("Tracer width", &settings::visuals::world::bullet_tracers::width,.5f,5.f,"%.1f px",ImGuiSliderFlags_AlwaysClamp);
                }
                ImGui::EndDisabled();
                if(!bullet_tracers::available()) ImGui::TextUnformatted("Unavailable for this client build");
                ImGui::EndChild();

                ImGui::SameLine(row_width + settings::menu::styles::margin);
                ImGui::BeginChild(xorstr("vis_sect_2"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);

                //add_child_label(ImGui::GetCursorScreenPos(), "GENERAL", active_tab);
                ImGui::Spacing();
                zero_toggle(xorstr("Fullbright"), &settings::visuals::world::fullbright, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Spectator list"), &settings::visuals::world::spectator_list, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle("Hide chams from capture", &settings::visuals::chams::hide_from_capture, ImVec2(row_width - 30, checkboxSizeEx));
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Capture hiding renders the scene twice and costs FPS.");
                ImGui::Spacing();
                ImGui::Spacing();
                ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("FAKE MODEL CHAMS"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();

                imgui_checkbox_col(xorstr("Fake chams"), &settings::antihit::visuals::fake_model::enable, settings::antihit::visuals::colors::fake_model, row_width);
                ImGui::TextColored(ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]), xorstr("Fake type"));
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
                ImGui::Combo("##Fake_type", &settings::antihit::visuals::fake_model::material_type, chams_types, 4);
                ImGui::Spacing();
                ImGui::Spacing();
                ImGui::Spacing();

                ImGui::EndChild();
                ImGui::SameLine((row_width + settings::menu::styles::margin)*2);
                ImGui::BeginChild("local_hand_chams",ImVec2(row_width,row_height),ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("HAND CHAMS"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();

                //add_child_label(ImGui::GetCursorScreenPos(), "HANDS", active_tab);
                imgui_checkbox_col(xorstr("Hands chams"), &settings::visuals::chams::hands::enable, settings::visuals::chams::colors::hands, row_width);
                zero_toggle(xorstr("Draw original model"), &settings::visuals::chams::hands::draw_original_model, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::TextColored(ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]), xorstr("Type"));
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
                ImGui::Combo("##Type", &settings::visuals::chams::hands::material_type, chams_types, 4);

                ImGui::EndChild();

                ImGui::PopStyleVar();
                end_animated_tab();
            }
            if (begin_animated_tab(xorstr("Player"))) {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                // Первая колонка (GENERAL + ESP) - объедини их в один BeginChild
                ImGui::BeginChild(xorstr("vis_sect_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("GENERAL"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "GENERAL", active_tab);
                zero_toggle(xorstr("Enabled"), &settings::visuals::esp::players::enable, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Draw dormant"), &settings::visuals::esp::players::dormant, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "ESP", active_tab);
                imgui_checkbox_col(xorstr("Box"), &settings::visuals::esp::players::box, settings::visuals::esp::players::colors::box, row_width);
                if (settings::visuals::esp::players::box) {
                    zero_toggle(xorstr("Box Outline"), &settings::visuals::esp::players::box_outline, ImVec2(row_width - 30, checkboxSizeEx));
                    zero_toggle(xorstr("Box Team Color"), &settings::visuals::esp::players::box_team_col, ImVec2(row_width - 30, checkboxSizeEx));
                }
                imgui_checkbox_col(xorstr("Skeleton"), &settings::visuals::esp::players::skeleton.enabled, settings::visuals::esp::players::colors::skeleton, row_width);
                imgui_checkbox_col(xorstr("Health Bar"), &settings::visuals::esp::players::health_bar, settings::visuals::esp::players::colors::health_bar, row_width);
                if (settings::visuals::esp::players::health_bar) {
                    ImGui::SliderFloat(xorstr("Thickness"), &settings::visuals::esp::players::health_bar_thick, 0.f, 2.f, "%.3f", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                }
                imgui_checkbox_col_vis(ICON_FA_COG, xorstr("Name"), settings::visuals::esp::players::colors::name, &settings::visuals::esp::players::name, row_width);
                imgui_checkbox_col_vis(ICON_FA_COG "##", xorstr("Health Text"), settings::visuals::esp::players::colors::health_text, &settings::visuals::esp::players::health_text, row_width);
                imgui_checkbox_col_vis(ICON_FA_COG "##5", xorstr("Armor"), settings::visuals::esp::players::colors::armor, &settings::visuals::esp::players::armor, row_width);
                imgui_checkbox_col_vis(ICON_FA_COG "##1", xorstr("Weapon"), settings::visuals::esp::players::colors::weapon_name, &settings::visuals::esp::players::weapon_name, row_width);
                imgui_checkbox_col_vis(ICON_FA_COG "##2", xorstr("User Group"), settings::visuals::esp::players::colors::user_group, &settings::visuals::esp::players::user_group, row_width);
                imgui_checkbox_col_vis(ICON_FA_COG "##3", xorstr("Team"), settings::visuals::esp::players::colors::rp_team, &settings::visuals::esp::players::rp_team, row_width);
                imgui_checkbox_col_vis(ICON_FA_COG "##4", xorstr("Distance"), settings::visuals::esp::players::colors::distance, &settings::visuals::esp::players::distance, row_width);

                ImGui::SliderInt(xorstr("Dist Draw"), &settings::visuals::esp::players::render_distance, 0, 50000, "%d m", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                ImGui::EndChild();

                ImGui::SameLine(row_width + settings::menu::styles::margin);
                ImGui::BeginChild(xorstr("vis_sect_3"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("PREVIEW"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();

                const ImVec2 available=ImGui::GetContentRegionAvail();
                const float image_h=(std::min)((std::max)(64.f,available.y-40.f),
                    (std::max)(32.f,available.x-80.f)/vis_preview_asset::aspect);
                const ImVec2 img_size(image_h*vis_preview_asset::aspect,image_h);
                const ImVec2 cursor=ImGui::GetCursorScreenPos();
                const ImVec2 preview_pos(cursor.x+(available.x-img_size.x)*.5f,cursor.y+20.f);
                ImGui::SetCursorScreenPos(preview_pos);
                if(auto* texture=textures["shaxter_image"])
                    ImGui::Image((ImTextureID)(intptr_t)texture,img_size,
                        ImVec2(vis_preview_asset::left/vis_preview_asset::width,vis_preview_asset::top/vis_preview_asset::height),
                        ImVec2(vis_preview_asset::right/vis_preview_asset::width,vis_preview_asset::bottom/vis_preview_asset::height));
                display_vis_preview(preview_pos,img_size);
                ImGui::EndChild();

                ImGui::SameLine((row_width + settings::menu::styles::margin) * 2);
                ImGui::BeginChild(xorstr("vis_sect_4"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("MODEL"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "MODEL", active_tab);

                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("PLAYER CHAMS"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();

                imgui_checkbox_col(xorstr("Visible chams"), &settings::visuals::chams::players::enable, settings::visuals::chams::colors::players, row_width);
                ImGui::Combo(xorstr("Type"), &settings::visuals::chams::players::material_type, chams_types, 4);
                ImGui::Spacing();
                zero_toggle(xorstr("Draw original model"), &settings::visuals::chams::players::draw_original_model, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::Spacing();
                ImGui::Spacing();
                ImGui::Spacing();

                //add_child_label(ImGui::GetCursorScreenPos(), "BACKTRACK", active_tab);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("BACKTRACK CHAMS"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                imgui_checkbox_col(xorstr("Backtrack chams"), &settings::aimbot::visuals::backtrack::enable, settings::aimbot::visuals::colors::backtrack, row_width);
                ImGui::Combo(xorstr("Type##1"), &settings::aimbot::visuals::backtrack::material_type, chams_types, 4);
                ImGui::EndChild();

                ImGui::PopStyleVar();
                end_animated_tab();
            }
            if (begin_animated_tab(xorstr("Entity"))) {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                // Первая колонка (GENERAL + ESP)
                ImGui::BeginChild(xorstr("vis_sect_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("GENERAL"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "GENERAL", active_tab);
                zero_toggle(xorstr("Enabled"), &settings::visuals::esp::entity::enable, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Draw dormant"), &settings::visuals::esp::entity::dormant, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::Spacing();
                //add_child_label(ImGui::GetCursorScreenPos(), "ESP", active_tab);
                imgui_checkbox_col(xorstr("Name"), &settings::visuals::esp::entity::name, settings::visuals::esp::entity::colors::name, row_width);
                imgui_checkbox_col(xorstr("Box"), &settings::visuals::esp::entity::box, settings::visuals::esp::entity::colors::box, row_width);
                ImGui::SliderInt(xorstr("Distance"), &settings::visuals::esp::entity::render_distance, 0, 50000, "%d m", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                ImGui::EndChild();

                ImGui::SameLine(row_width + settings::menu::styles::margin);
                ImGui::BeginChild(xorstr("vis_sect_2"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("PREVIEW"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();

                // Центрируем изображение
                ImVec2 img_size = ImVec2(row_width - settings::menu::styles::margin * 4, row_height - settings::menu::styles::margin * 24);
                ImVec2 start_pos = ImGui::GetCursorPos();
                ImVec2 center_pos = ImVec2(
                    start_pos.x + (row_width - img_size.x) / 4.f,
                    start_pos.y + (row_height - img_size.y) / 4.f
                );
                ImGui::SetCursorPos(center_pos);
                imgui_drawimage("printer_image", img_size);

                // Для display_vis_preview_ent тоже центрируем
                ImVec2 preview_pos = ImVec2(
                    ImGui::GetWindowPos().x + center_pos.x,
                    ImGui::GetWindowPos().y + center_pos.y
                );
                display_vis_preview_ent(preview_pos, img_size);
                ImGui::EndChild();

                ImGui::SameLine((row_width + settings::menu::styles::margin) * 2);
                ImGui::BeginChild(xorstr("vis_sect_3"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                //add_child_label(ImGui::GetCursorScreenPos(), "MODEL", active_tab);

                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("ENTITY CHAMS"));
                ImGui::PopStyleColor();
                ImGui::Spacing();
                ImGui::Spacing();

                imgui_checkbox_col(xorstr("Visible chams"), &settings::visuals::chams::entity::enable, settings::visuals::chams::colors::entity, row_width);
                ImGui::Combo(xorstr("Type"), &settings::visuals::chams::entity::material_type, chams_types, 4);
                ImGui::Spacing();
                zero_toggle(xorstr("Draw original model"), &settings::visuals::chams::entity::draw_original_model, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::EndChild();

                ImGui::PopStyleVar();
                end_animated_tab();
            }
            ImGui::EndTabBar();
        }
        draw_over_items();
    }
    else if (active_tab == 2) { // MISC
        if (ImGui::BeginTabBar(xorstr("misc_tabbar"), ImGuiTabBarFlags_FittingPolicyScroll | ImGuiTabBarFlags_NoTabListScrollingButtons))
        {
            if (begin_animated_tab(xorstr("Settings")))
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                ImGui::BeginChild(xorstr("misc_sect_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                imgui_checkbox_bind(ICON_FA_COG, xorstr("Third person"), &settings::miscellaneous::globals::third_person::enable, &settings::miscellaneous::globals::third_person::hotkey, row_width);
                if (settings::miscellaneous::globals::third_person::enable) {
                    ImGui::SliderInt(xorstr("Distance"), &settings::miscellaneous::globals::third_person::distance, 0, 1000, "%d m", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                }
                ImGui::Spacing();

                imgui_checkbox_bind(ICON_FA_COG "##freecam", xorstr("Freecam"), &settings::miscellaneous::globals::freecam::enable, &settings::miscellaneous::globals::freecam::hotkey, row_width);
                if (settings::miscellaneous::globals::freecam::enable) {
                    ImGui::SliderFloat(xorstr("Speed"), &settings::miscellaneous::globals::freecam::speed, 1.f, 20.f, "%.1f", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                }
                ImGui::Spacing();
                ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("HITMARKERS"));
                ImGui::PopStyleColor();
                ImGui::Spacing();

                zero_toggle(xorstr("Enable hitmarkers"), &settings::miscellaneous::globals::hitmarkers::enable, ImVec2(row_width - 30, checkboxSizeEx));
                if (settings::miscellaneous::globals::hitmarkers::enable) {
                    zero_toggle(xorstr("Visual hitmarkers"), &settings::miscellaneous::globals::hitmarkers::visual, ImVec2(row_width - 30, checkboxSizeEx));

                    if (settings::miscellaneous::globals::hitmarkers::visual) {
                        const char* hitmarker_modes[] = { "Hit position", "Screen center" };
                        ImGui::TextColored(ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]), xorstr("Hitmarker mode"));
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
                        ImGui::Combo("##hitmarker_mode", &settings::miscellaneous::globals::hitmarkers::mode, hitmarker_modes, 2);
                    }

                    const char* hitmarker_sounds[] = { "None", "Sound 1", "Sound 2", "Sound 3", "Sound 4", "Sound 5", "Sound 6", "Sound 7", "Sound 8", "Sound 9" };
                    ImGui::TextColored(ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]), xorstr("Hitmarker sound"));
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
                    ImGui::Combo("##hitmarker_sound", &settings::miscellaneous::globals::hitmarkers::hitmarker_sound, hitmarker_sounds, 10);

                    ImGui::TextColored(ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]), xorstr("Killmarker sound"));
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
                    ImGui::Combo("##killmarker_sound", &settings::miscellaneous::globals::hitmarkers::killmarker_sound, hitmarker_sounds, 10);

                    ImGui::TextColored(ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]), xorstr("Volume"));
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10);
                    ImGui::SliderFloat("##hitmarker_volume", &settings::miscellaneous::globals::hitmarkers::volume, 0.0f, 1.0f, "%.2f");
                }
                ImGui::Spacing();
                ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(settings::menu::colors::selection[0], settings::menu::colors::selection[1], settings::menu::colors::selection[2], settings::menu::colors::selection[3]));
                ImGui::Text(xorstr("MOVEMENT"));
                ImGui::PopStyleColor();
                ImGui::Spacing();

                zero_toggle(xorstr("Bunny hop"), &settings::miscellaneous::movement::bhop, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Auto strafe"), &settings::miscellaneous::movement::air_strafe, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::EndChild();

                ImGui::SameLine(row_width + settings::menu::styles::margin);

                ImGui::BeginChild(xorstr("misc_sect_2"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                //add_child_label(ImGui::GetCursorScreenPos(), "EXTRA", active_tab);
                static char name_changer[256] = "";
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 65.0f);
                ImGui::Text(xorstr("Name changer"));
                ImGui::SetNextItemWidth(row_width - 20);
                ImGui::InputText(xorstr("##name_changer"), name_changer, IM_ARRAYSIZE(name_changer));
                if (ImGui::Button(xorstr("Change name"), ImVec2(row_width - 20, 30))) {
                    c_net_channel* net_channel = interfaces::engine->get_net_channel();
                    if (net_channel) {
                        NET_SetConVar net_name(xorstr("name"), utilities::host_cleanup_con_var_string_value(name_changer));
                        net_channel->send_net_msg(net_name, true);
                    }
                }
				ImGui::Spacing();
                zero_toggle(xorstr("Custom loadscreen"), &settings::menu::custom_loading_screen::enable, ImVec2(row_width - 30, checkboxSizeEx));
                if (settings::menu::custom_loading_screen::enable) {
                    ImGui::SetNextItemWidth(row_width - 20);
                    ImGui::InputText(xorstr("##loading_url"), settings::menu::custom_loading_screen::url, IM_ARRAYSIZE(settings::menu::custom_loading_screen::url));
                }
                ImGui::Spacing();
                ImGui::Spacing();
                imgui_bind_button("menu_hotkey_bind", &settings::menu::menu_hotkey, ImVec2(row_width - 20, 35));
                ImGui::Spacing();
                if (ImGui::Button(xorstr("Unload"), ImVec2(row_width - 20, 35)))
                    globals::unload = true;
                ImGui::EndChild();

                ImGui::SameLine((row_width + settings::menu::styles::margin) * 2);

                ImGui::BeginChild(xorstr("misc_sect_3"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                //add_child_label(ImGui::GetCursorScreenPos(), "MENU COLORS", active_tab);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.f);
                ImGui::ColorEdit4(xorstr("Window background"), settings::menu::colors::window_bg, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Child background"), settings::menu::colors::child_bg, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Inactive text"), settings::menu::colors::text_inactive, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Text"), settings::menu::colors::text, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Accent"), settings::menu::colors::selection, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Accent highlight"), settings::menu::colors::selection_high, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Border"), settings::menu::colors::border, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Button"), settings::menu::colors::button, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Hovered button"), settings::menu::colors::button_hover, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Clicked button"), settings::menu::colors::button_clicked, ImGuiColorEditFlags_NoInputs);

                ImGui::ColorEdit4(xorstr("Hovered background"), settings::menu::colors::frame_bg_hover, ImGuiColorEditFlags_NoInputs);
                ImGui::ColorEdit4(xorstr("Active background"), settings::menu::colors::frame_bg_active, ImGuiColorEditFlags_NoInputs);

                ImGui::SliderFloat(xorstr("Rounding"), &settings::menu::styles::rounding, 0.f, 20.f, "%.2f px", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                ImGui::SliderFloat(xorstr("Margin"), &settings::menu::styles::margin, 0.f, 20.f, "%.2f px", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                ImGui::SliderFloat(xorstr("Animation time"), &settings::menu::styles::anim_speed, 0.f, 5.f, "%.2f s", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                ImGui::SliderFloat(xorstr("Padding X"), &settings::menu::styles::tab_padding.x, 0.f, 15.f, "%.2f px", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);
                ImGui::SliderFloat(xorstr("Padding Y"), &settings::menu::styles::tab_padding.y, 0.f, 15.f, "%.2f px", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);

                static bool enable_sfx = true;
                zero_toggle(xorstr("Play SFX"), &enable_sfx, ImVec2(checkboxSize[0], check_size));
                settings::menu::styles::play_sfx = enable_sfx ? 1.f : 0.f;

                ImGui::SliderFloat(xorstr("Scrollbar width"), &settings::menu::styles::scroll_width, 0.f, 25.f, "%.2f px", ImGuiSliderFlags_FixedWidth | ImGuiSliderFlags_AlwaysClamp, checkboxSize[0]);


                ImGui::PopStyleVar();

                ImGui::EndChild();

                ImGui::PopStyleVar(); // для WindowPadding
                end_animated_tab();
            }
        }
		ImGui::EndTabBar();
    }
    else if (active_tab == 3) { // LUA
        if (ImGui::BeginTabBar(xorstr("lua_tabbar"), ImGuiTabBarFlags_FittingPolicyScroll | ImGuiTabBarFlags_NoTabListScrollingButtons))
        {
            if (begin_animated_tab(xorstr("Lua")))
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                static char lua_code_buffer[524288] = "-- Write your Lua code here\nprint(\"Hello World!\")";
                static bool buffer_initialized = false;
                if (!buffer_initialized) {
                    buffer_initialized = true;
                    memset(lua_code_buffer, 0, sizeof(lua_code_buffer));
                    sprintf_s(lua_code_buffer, sizeof(lua_code_buffer), "-- Write your Lua code here\nprint(\"Hello World!\")");
                }

                ImGui::BeginChild(xorstr("lua_sect_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                //add_child_label(ImGui::GetCursorScreenPos(), "FILES", active_tab);
                ImGui::BeginListBox("##lua_list", ImVec2(-FLT_MIN, row_height - 150));
                for (size_t i = 0; i < scripts.size(); i++) {
                    if (ImGui::Selectable((scripts[i] + xorstr(".lua")).c_str(), selected_script == i)) {
                        selected_script = i;
                        std::ifstream file(lua_dir + scripts[i] + xorstr(".lua"));
                        if (file.is_open()) {
                            std::string code((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
                            file.close();
                            memset(lua_code_buffer, 0, sizeof(lua_code_buffer));
                            strncpy(lua_code_buffer, code.c_str(), sizeof(lua_code_buffer) - 1);
                        }
                    }
                }
                ImGui::EndListBox();
                if (ImGui::Button(xorstr("New file"), ImVec2(row_width - 20, 28))) {
                    selected_script = -1;
                    memset(lua_code_buffer, 0, sizeof(lua_code_buffer));
                    sprintf_s(lua_code_buffer, sizeof(lua_code_buffer), "-- Write your Lua code here\nprint(\"Hello World!\")");
                }
                if (ImGui::Button(xorstr("Save file"), ImVec2(row_width - 20, 28))) {
                    if (selected_script >= 0 && selected_script < scripts.size()) {
                        std::ofstream file(lua_dir + scripts[selected_script] + xorstr(".lua"));
                        if (file.is_open()) {
                            file << lua_code_buffer;
                            file.close();
                        }
                    }
                }
                if (ImGui::Button(xorstr("Refresh"), ImVec2(row_width - 20, 28))) {
                    scripts = utilities::get_files_from_folder(lua_dir, "", xorstr(".lua"));
                }
                ImGui::EndChild();

                ImGui::SameLine(row_width + settings::menu::styles::margin);

                ImGui::BeginChild(xorstr("lua_sect_2"), ImVec2(row_width * 2 + settings::menu::styles::margin, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                //add_child_label(ImGui::GetCursorScreenPos(), "EDITOR", active_tab);
                if (selected_script >= 0 && selected_script < scripts.size()) {
                    ImGui::Text((scripts[selected_script] + ".lua").c_str());
                }
                else {
                    ImGui::Text(xorstr("New file"));
                }
                ImGui::InputTextMultiline("##LuaEditor", lua_code_buffer, sizeof(lua_code_buffer), ImVec2(row_width * 2 - 30, row_height - 120), ImGuiInputTextFlags_AllowTabInput);
                float button_width = (row_width * 2 - 50) / 2;
                if (ImGui::Button(xorstr("Run script"), ImVec2(button_width, 35))) {
                    globals::waiting_to_be_executed.clear();
                    globals::waiting_to_be_executed.push_back(lua_code_buffer);
                }
                ImGui::SameLine();
                if (ImGui::Button(xorstr("Clear"), ImVec2(button_width, 35))) {
                    memset(lua_code_buffer, 0, sizeof(lua_code_buffer));
                    sprintf_s(lua_code_buffer, sizeof(lua_code_buffer), "-- Write your Lua code here\nprint(\"Hello World!\")");
                }
                ImGui::EndChild();

                ImGui::PopStyleVar();
                end_animated_tab();
            }
        }
		ImGui::EndTabBar();
    }
    else if (active_tab == 4) { // CONFIG
        if (ImGui::BeginTabBar(xorstr("config_tabbar"), ImGuiTabBarFlags_FittingPolicyScroll | ImGuiTabBarFlags_NoTabListScrollingButtons))
        {
            if (begin_animated_tab(xorstr("Config")))
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                ImGui::BeginChild(xorstr("cfg_sect_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                //add_child_label(ImGui::GetCursorScreenPos(), "CONFIG", active_tab);
                ImGui::BeginListBox("##config_list", ImVec2(-FLT_MIN, row_height - 100));
                for (size_t i = 0; i < configs.size(); i++) {
                    if (ImGui::Selectable(configs[i].c_str())) {
                        config_manager::load(configs[i]);
                    }
                }
                ImGui::EndListBox();
                if (ImGui::Button(xorstr("Open folder"), ImVec2(-FLT_MIN, 35))) {
                    std::wstring stemp = std::wstring(cfg_dir.begin(), cfg_dir.end());
                    LPCWSTR sw = stemp.c_str();
                    ShellExecute(NULL, L"open", sw, NULL, NULL, SW_SHOWNORMAL);
                }
                ImGui::EndChild();

                ImGui::SameLine(0, settings::menu::styles::margin);

                ImGui::BeginChild(xorstr("cfg_sect_2"), ImVec2(row_width * 2 + settings::menu::styles::margin, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                ImGui::SameLine();

                static char cfg_name[32] = "";
                ImGui::Text("Save config:");
                ImGui::SetNextItemWidth(row_width * 2 - 20);
                ImGui::InputText("##cfg_name", cfg_name, IM_ARRAYSIZE(cfg_name));
				ImGui::Spacing();
                if (ImGui::Button(xorstr("Save"), ImVec2(row_width * 2 - 20, 35))) {
                    config_manager::save(cfg_name);
                }
                if (ImGui::Button(xorstr("Refresh"), ImVec2(row_width * 2 - 20, 35))) {
                    configs = utilities::get_files_from_folder(cfg_dir, "", xorstr(".ftg"));
                }
                ImGui::SameLine();
                ImGui::EndChild();

                ImGui::PopStyleVar();
                end_animated_tab();
            }
        }
		ImGui::EndTabBar();
    }
    else if (active_tab == 5) { // LISTS
        row_width=(contentWidth-settings::menu::styles::margin)/2;
        if (ImGui::BeginTabBar(xorstr("lists_tabbar"), ImGuiTabBarFlags_FittingPolicyScroll | ImGuiTabBarFlags_NoTabListScrollingButtons))
        {
            if (begin_animated_tab(xorstr("Lists")))
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(settings::menu::styles::margin, settings::menu::styles::margin));

                ImGui::BeginChild(xorstr("list_sect_1"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                //add_child_label(ImGui::GetCursorScreenPos(), "ENTITIES", active_tab);
                static char ent_search_field[128] = "";
                ImGui::TextUnformatted("Entities");
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputText("##entity_search", ent_search_field, sizeof(ent_search_field));
                ImGui::BeginListBox(xorstr("##ent_list"), ImVec2(-FLT_MIN, row_height - 100));
                utilities::update_entity_list(settings::visuals::esp::entity::list);
                std::string ent_search_str(ent_search_field);
                std::transform(ent_search_str.begin(), ent_search_str.end(), ent_search_str.begin(), ::tolower);
                for (auto item : settings::visuals::esp::entity::list.items())
                {
                    bool temp = item.value();
                    std::string cur_itm(item.key().c_str());
                    std::transform(cur_itm.begin(), cur_itm.end(), cur_itm.begin(), ::tolower);
                    if ((ent_search_str.empty() || cur_itm.find(ent_search_str) != std::string::npos))
                        ImGui::Selectable(item.key().c_str(), &temp);
                    item.value() = temp;
                }
                ImGui::EndListBox();
                ImGui::EndChild();

                ImGui::SameLine(row_width + settings::menu::styles::margin);

                ImGui::BeginChild(xorstr("list_sect_2"), ImVec2(row_width, row_height), ImGuiChildFlags_Borders, ImGuiWindowFlags_AlwaysUseWindowPadding);
                //add_child_label(ImGui::GetCursorScreenPos(), "FRIENDS", active_tab);
                static char friend_search_field[128] = "";
                ImGui::TextUnformatted("Friends");
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputText("##friend_search", friend_search_field, sizeof(friend_search_field));
                ImGui::BeginListBox(xorstr("##friend_list"), ImVec2(-FLT_MIN, row_height - 175));
                utilities::update_friend_list(settings::visuals::esp::players::friend_list);
                std::string friend_search_str(friend_search_field);
                std::transform(friend_search_str.begin(), friend_search_str.end(), friend_search_str.begin(), ::tolower);
                for (auto item : settings::visuals::esp::players::friend_list.items())
                {
                    bool temp = item.value();
                    std::string cur_itm(item.key().c_str());
                    std::transform(cur_itm.begin(), cur_itm.end(), cur_itm.begin(), ::tolower);
                    if ((friend_search_str.empty() || cur_itm.find(friend_search_str) != std::string::npos))
                        ImGui::Selectable(item.key().c_str(), &temp);
                    item.value() = temp;
                }
                ImGui::EndListBox();
                zero_toggle(xorstr("Ignore Aimbot"), &settings::visuals::esp::players::friend_ignore_aim, ImVec2(row_width - 30, checkboxSizeEx));
                zero_toggle(xorstr("Ignore Visuals"), &settings::visuals::esp::players::friend_ignore_vis, ImVec2(row_width - 30, checkboxSizeEx));
                ImGui::EndChild();

                ImGui::PopStyleVar();
                end_animated_tab();
            }
        }
		ImGui::EndTabBar();
    }

    ImGui::PopStyleColor();
    ImGui::EndChild();

    ImGui::PopStyleVar();

    ImGui::EndDisabled();
    ImGui::End();
    ImGui::PopFont();

    auto& context = *ImGui::GetCurrentContext();
    const ULONGLONG now = GetTickCount64();
    if (!toggle_sound_played && context.ActiveId && context.ActiveId != previous_active) sound(scuni_esp::MenuSound::Click);
    else if (!toggle_sound_played && context.HoveredId && context.HoveredId != previous_hover && now-last_hover_sound>=75) {
        sound(scuni_esp::MenuSound::Hover); last_hover_sound=now;
    }
    previous_active=context.ActiveId; previous_hover=context.HoveredId;
    ImGui::PopStyleColor(27);
    ImGui::PopStyleVar(15);
}
