#include "hooks.h"

#include "handles/wndproc.h"
#include "handles/d3d9/present.h"
#include "handles/d3d9/reset.h"
#include "handles/html_panel/load_url.h"
#include "handles/html_panel/paint.h"
#include "handles/client_mode_shared/override_view.h"
#include "handles/net_channel/send_datagram.h"
#include "handles/net_channel/send_net_msg.h"
#include "handles/panel/paint_traverse.h"
#include "handles/hl_client/create_move.h"
#include "handles/hl_client/write_user_cmd_delta_to_buffer.h"
#include "handles/hl_client/frame_stage_notify.h"
#include "handles/view_render/render_view.h"
#include "handles/model_render/draw_model_execute.h"
#include "handles/prediction/run_command.h"
#include "handles/multiplayer_anim_state/update.h"
#include "handles/lua_interface/run_string_ex.h"
#include "handles/engine_client/set_view_angles.h"
#include "handles/engine_client/cl_move.h"

void hooks::initialize()
{
    fakelags::init();

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::panel, 41), &handles::paint_traverse, (LPVOID*)&handles::originals::paint_traverse))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::hl_client, 21), &handles::create_move, (LPVOID*)&handles::originals::create_move))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::hl_client, 23), &handles::write_user_cmd_delta_to_buffer, (LPVOID*)&handles::originals::write_user_cmd_delta_to_buffer))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::hl_client, 35), &handles::frame_stage_notify, (LPVOID*)&handles::originals::frame_stage_notify))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::engine, 20), &handles::set_view_angles, (LPVOID*)&handles::originals::set_view_angles))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::view_render, 6), &handles::render_view, (LPVOID*)&handles::originals::render_view))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::model_render, 20), &handles::draw_model_execute, (LPVOID*)&handles::originals::draw_model_execute))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::prediction, 17), &handles::run_command, (LPVOID*)&handles::originals::run_command))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::get_virtual((PVOID**)interfaces::client_mode_shared, 16), &handles::override_view, (LPVOID*)&handles::originals::override_view))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::pattern_scanner(xorstr("gameoverlayrenderer64.dll"), xorstr("40 53 55 56 57 41 56 41 57 48 81 EC A8 00 00 00 4C 8B FA 48 8B F9 48 8B D1 49 8B E9 48 8D 0D ? ? ? ? 4D 8B F0")), &handles::present, (LPVOID*)&handles::originals::present))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::pattern_scanner(xorstr("gameoverlayrenderer64.dll"), xorstr("48 89 5C 24 ? 48 89 74 24 ? 57 48 83 EC 50 48 8B F2 48 8B F9 48 8B D1")), &handles::reset, (LPVOID*)&handles::originals::reset))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::relative_to_absolute((uintptr_t)memory::pattern_scanner(xorstr("menusystem.dll"), xorstr("E8 ? ? ? ? EB 17 48 8B 0D ? ? ? ?")), 1, 5), &handles::html_panel_load_url, (LPVOID*)&handles::originals::html_panel_load_url))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::pattern_scanner(xorstr("menusystem.dll"), xorstr("40 57 48 83 EC 40 48 8B F9")), &handles::html_panel_paint, (LPVOID*)&handles::originals::html_panel_paint))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::pattern_scanner(xorstr("client.dll"), xorstr("48 89 5C 24 ? 57 48 83 EC 50 48 8B B9 ? ? ? ? 48 8B D9 0F 29 74 24 ? 0F 28 F2 0F 29")), &handles::multiplayer_anim_state_update, (LPVOID*)&handles::originals::multiplayer_anim_state_update))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::pattern_scanner(xorstr("lua_shared.dll"), xorstr("48 89 5C 24 ? 48 89 74 24 ? 48 89 7C 24 ? 55 41 56 41 57 48 8D AC 24 60 FF FF FF 48 81 EC A0 01 00 00")), &handles::run_string_ex, (LPVOID*)&handles::originals::run_string_ex))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::pattern_scanner(xorstr("engine.dll"), xorstr("48 89 5C 24 ? 48 89 6C 24 ? 48 89 7C 24 ? 41 56 48 83 EC 20 48 8B F9 45 0F B6 F1 48 81 C1 C4 00 00 00")), &handles::send_net_msg, (LPVOID*)&handles::originals::send_net_msg))
        throw;

    if (!min_hook.create_hook((LPVOID)memory::pattern_scanner(xorstr("engine.dll"), xorstr("48 89 5C 24 20 55 48 8D AC 24 70 F0 FF FF B8 90 10 00 00 E8 ? ? ? ? 48 2B E0 83 3D ? ? ? ? 02 0F B6 DA")), &handles::cl_move, (LPVOID*)&handles::originals::cl_move))
       throw;

    bullet_tracers::initialize();

    if (!min_hook.enable_hook())
        throw;

    handles::originals::wndproc = (WNDPROC)SetWindowLongPtrW(interfaces::window, GWLP_WNDPROC, (LONG_PTR)handles::wndproc);

    globals::deathEvent = new hooks::death_event();
    globals::damageEvent = new hooks::damage_event();

    interfaces::game_event_manager->add_listener((i_game_event_listener2*)globals::deathEvent, "entity_killed", false);
    interfaces::game_event_manager->add_listener((i_game_event_listener2*)globals::damageEvent, "player_hurt", false);
}

void hooks::check_menu_hotkey() {
    static bool was_pressed = false;

    if (settings::menu::menu_hotkey.key != ImGuiKey_None) {
        bool is_pressed = false;

        switch (settings::menu::menu_hotkey.type) {
        case hotkey_t::always_on:
            is_pressed = true;
            break;
        case hotkey_t::hold:
            is_pressed = ImGui::IsKeyDown(settings::menu::menu_hotkey.key);
            break;
        case hotkey_t::toggle:
            if (ImGui::IsKeyPressed(settings::menu::menu_hotkey.key, false)) {
                is_pressed = true;
            }
            break;
        case hotkey_t::force_disable:
            is_pressed = false;
            break;
        }

        if (is_pressed && !was_pressed) {
            settings::menu::opened = !settings::menu::opened;
        }

        was_pressed = is_pressed;
    }
}


void hooks::shutdown()
{
    interfaces::game_event_manager->remove_listener((i_game_event_listener2*)globals::deathEvent);
    interfaces::game_event_manager->remove_listener((i_game_event_listener2*)globals::damageEvent);

    min_hook.remove_all_hooks();
    bullet_tracers::clear();

    SetWindowLongPtrW(interfaces::window, GWLP_WNDPROC, (LONG_PTR)handles::originals::wndproc);

    if (globals::overlay_popup_panel)
    {
        interfaces::panel->set_key_board_input_enabled(globals::overlay_popup_panel, false);
        interfaces::panel->set_mouse_input_enabled(globals::overlay_popup_panel, false);
    }

    fakelags::apply(true);

    //https://api.facepunch.com/api/public/manifest?public_key=RWsOQQrO860EaGY3qPsSsBQSev3gNO0KrcF3kv4Rl5frjE9OuUKQgAsRutxMZ4aU
    const char* script = xorstr(R"(
    UpdateNewsList([
       {
          "Date":"2025-03-26T03:00:00",
          "ShortName":"march-2025-update",
          "Title":"March 2025 Update",
          "HeaderImage":"https://files.facepunch.com/rubat/2025/March26-1211-BlueDuiker.jpg",
          "SummaryHtml":"Shaders, new content and many other improvements.",
          "Url":"https://gmod.facepunch.com/blog/march-2025-update/",
          "Tags":"Update"
       },
       {
          "Date":"2024-10-29T03:00:00",
          "ShortName":"october-2024-update",
          "Title":"October 2024 Update",
          "HeaderImage":"https://files.facepunch.com/rubat/2024/October28-698-PracticalAmericanquarterhorse.jpg",
          "SummaryHtml":"Optimizations, Half-Life 2 animation fixes, and more.",
          "Url":"https://gmod.facepunch.com/blog/october-2024-update/",
          "Tags":"update"
       },
       {
          "Date":"2024-07-31T02:00:00",
          "ShortName":"july-2024-update",
          "Title":"July 2024 Update",
          "HeaderImage":"https://files.facepunch.com/rubat/2024/July29-384-BothQueenconch.jpg",
          "SummaryHtml":"Crash fixes, new features and much more.",
          "Url":"https://gmod.facepunch.com/blog/july-2024-update/",
          "Tags":"update"
       },
       {
          "Date":"2024-03-13T04:00:00",
          "ShortName":"march-2024-update",
          "Title":"March 2024 Update",
          "HeaderImage":"https://files.facepunch.com/rubat/1b1311b1/march2024cheap.jpg",
          "SummaryHtml":"This update brings a new default crosshair for the base game, ability to customize your crosshair, as well as plethora of other changes.",
          "Url":"https://gmod.facepunch.com/blog/march-2024-update/",
          "Tags":"update"
       },
       {
          "Date":"2024-02-28T07:11:00",
          "ShortName":"march-2024-update-soon",
          "Title":"March 2024 update is coming soon",
          "HeaderImage":"https://files.facepunch.com/rubat/1b2811b1/vGb0sP210X.png",
          "SummaryHtml":"Please help us test the upcoming update",
          "Url":"https://gmod.facepunch.com/blog/march-2024-update-soon/",
          "Tags":""
       }
    ], false);
    )");

    utilities::run_javascript(globals::menu_panel, script);
}
