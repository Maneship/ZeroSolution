#include "config_manager.h"

void config_manager::load(std::string name)
{
    try
    {
        std::filesystem::path dir("C:/xryak/configs");

        if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir))
            std::filesystem::create_directories(dir);

        std::ifstream file(dir / (name + ".ftg"));
        if (!file.is_open())
            return;

        nlohmann::json json = nlohmann::json::parse(file);

        file.close();

        nlohmann::json& menu = json["settings"]["menu"];
        menu["custom_loading_screen"]["enable"].get_to(settings::menu::custom_loading_screen::enable);
        strncpy(settings::menu::custom_loading_screen::url, menu["custom_loading_screen"]["url"].get<std::string>().c_str(), sizeof(settings::menu::custom_loading_screen::url));

        menu["styles"]["rounding"].get_to(settings::menu::styles::rounding);
        menu["styles"]["margin"].get_to(settings::menu::styles::margin);
        menu["styles"]["tab_padding"]["x"].get_to(settings::menu::styles::tab_padding.x);
        menu["styles"]["tab_padding"]["y"].get_to(settings::menu::styles::tab_padding.y);
        menu["styles"]["win_size"]["x"].get_to(settings::menu::styles::win_size.x);
        menu["styles"]["win_size"]["y"].get_to(settings::menu::styles::win_size.y);
        menu["styles"]["scroll_width"].get_to(settings::menu::styles::scroll_width);
        menu["styles"]["play_sfx"].get_to(settings::menu::styles::play_sfx);
        menu["styles"]["anim_speed"].get_to(settings::menu::styles::anim_speed);


        menu["colors"]["window_bg"].get_to(settings::menu::colors::window_bg);
        menu["colors"]["child_bg"].get_to(settings::menu::colors::child_bg);
        menu["colors"]["text_inactive"].get_to(settings::menu::colors::text_inactive);
        menu["colors"]["text"].get_to(settings::menu::colors::text);
        menu["colors"]["selection"].get_to(settings::menu::colors::selection);
        menu["colors"]["selection_high"].get_to(settings::menu::colors::selection_high);
        menu["colors"]["border"].get_to(settings::menu::colors::border);
        menu["colors"]["button"].get_to(settings::menu::colors::button);
        menu["colors"]["button_hover"].get_to(settings::menu::colors::button_hover);
        menu["colors"]["button_clicked"].get_to(settings::menu::colors::button_clicked);

        nlohmann::json& aimbot = json["settings"]["aimbot"];
        aimbot["globals"]["enable"].get_to(settings::aimbot::globals::enable);
        aimbot["globals"]["hotkey"]["key"].get_to(settings::aimbot::globals::hotkey.key);
        aimbot["globals"]["hotkey"]["type"].get_to(settings::aimbot::globals::hotkey.type);
        aimbot["globals"]["silent"].get_to(settings::aimbot::globals::silent);
        aimbot["globals"]["automatic_fire"].get_to(settings::aimbot::globals::automatic_fire);
        aimbot["globals"]["penetrate_walls"].get_to(settings::aimbot::globals::penetrate_walls);
        aimbot["globals"]["fov"].get_to(settings::aimbot::globals::fov);
        aimbot["globals"]["hitbox"].get_to(settings::aimbot::globals::hitbox);
        aimbot["globals"]["priority"].get_to(settings::aimbot::globals::priority);

        aimbot["accuracy"]["predict_spread"].get_to(settings::aimbot::accuracy::predict_spread);
        aimbot["accuracy"]["disable_recoil"].get_to(settings::aimbot::accuracy::disable_recoil);
        aimbot["accuracy"]["disable_visual_recoil"].get_to(settings::aimbot::accuracy::disable_visual_recoil);
        aimbot["accuracy"]["backtrack"].get_to(settings::aimbot::accuracy::backtrack);
        aimbot["accuracy"]["smooth"].get_to(settings::aimbot::accuracy::smooth);
        const auto multipoint_settings=aimbot.value("multipoint",nlohmann::json::object());
        settings::aimbot::multipoint::enable=multipoint_settings.value("enable",false);
        settings::aimbot::multipoint::scale=std::clamp(multipoint_settings.value("scale",60.f),0.f,95.f);


        aimbot["visuals"]["fov"].get_to(settings::aimbot::visuals::fov);
        aimbot["visuals"]["snaplines"].get_to(settings::aimbot::visuals::snaplines);

        aimbot["visuals"]["backtrack"]["enable"].get_to(settings::aimbot::visuals::backtrack::enable);
        aimbot["visuals"]["backtrack"]["material_type"].get_to(settings::aimbot::visuals::backtrack::material_type);

        aimbot["visuals"]["colors"]["fov"].get_to(settings::aimbot::visuals::colors::fov);
        aimbot["visuals"]["colors"]["snaplines"].get_to(settings::aimbot::visuals::colors::snaplines);
        aimbot["visuals"]["colors"]["backtrack"].get_to(settings::aimbot::visuals::colors::backtrack);

        nlohmann::json& antihit = json["settings"]["antihit"];
        antihit["fake_lags"]["enable"].get_to(settings::antihit::fake_lags::enable);
        antihit["fake_lags"]["count"].get_to(settings::antihit::fake_lags::count);
        antihit["fake_lags"]["method"].get_to(settings::antihit::fake_lags::method);

        antihit["fake_angles"]["enable"].get_to(settings::antihit::fake_angles::enable);
        antihit["fake_angles"]["hotkey"]["key"].get_to(settings::antihit::fake_angles::hotkey.key);
        antihit["fake_angles"]["hotkey"]["type"].get_to(settings::antihit::fake_angles::hotkey.type);
        antihit["fake_angles"]["yaw"].get_to(settings::antihit::fake_angles::yaw);
        antihit["fake_angles"]["pitch"].get_to(settings::antihit::fake_angles::pitch);
        antihit["fake_angles"]["at_target"].get_to(settings::antihit::fake_angles::at_target);
        antihit["fake_angles"]["invert_yaw"].get_to(settings::antihit::fake_angles::invert_yaw);
        antihit["fake_angles"]["fake_duck"].get_to(settings::antihit::fake_angles::fake_duck);

        antihit["visuals"]["fake_model"]["enable"].get_to(settings::antihit::visuals::fake_model::enable);
        antihit["visuals"]["fake_model"]["material_type"].get_to(settings::antihit::visuals::fake_model::material_type);

        antihit["visuals"]["colors"]["fake_model"].get_to(settings::antihit::visuals::colors::fake_model);

        nlohmann::json& visuals = json["settings"]["visuals"];
        const auto tracers=visuals.value("bullet_tracers",nlohmann::json::object());
        settings::visuals::world::bullet_tracers::enable=tracers.value("enable",false);
        settings::visuals::world::bullet_tracers::other_players=tracers.value("other_players",false);
        settings::visuals::world::bullet_tracers::duration=std::clamp(tracers.value("duration",1.5f),.1f,5.f);
        settings::visuals::world::bullet_tracers::width=std::clamp(tracers.value("width",1.5f),.5f,5.f);
        if(tracers.contains("color")) tracers["color"].get_to(settings::visuals::world::bullet_tracers::color);
        else { const float fallback[]={.47f,.85f,.96f,1.f}; std::copy(fallback,fallback+4,settings::visuals::world::bullet_tracers::color); }

        visuals["esp"]["players"]["enable"].get_to(settings::visuals::esp::players::enable);
        visuals["esp"]["players"]["dormant"].get_to(settings::visuals::esp::players::dormant);
        visuals["esp"]["players"]["box"].get_to(settings::visuals::esp::players::box);
        visuals["esp"]["players"]["box_outline"].get_to(settings::visuals::esp::players::box_outline);
        visuals["esp"]["players"]["box_team_col"].get_to(settings::visuals::esp::players::box_team_col);

        visuals["esp"]["players"]["name"]["enabled"].get_to(settings::visuals::esp::players::name.enabled);
        visuals["esp"]["players"]["name"]["pos"].get_to(settings::visuals::esp::players::name.pos);
        visuals["esp"]["players"]["name"]["team_col"].get_to(settings::visuals::esp::players::name.team_col);

        visuals["esp"]["players"]["rp_team"]["enabled"].get_to(settings::visuals::esp::players::rp_team.enabled);
        visuals["esp"]["players"]["rp_team"]["pos"].get_to(settings::visuals::esp::players::rp_team.pos);
        visuals["esp"]["players"]["rp_team"]["team_col"].get_to(settings::visuals::esp::players::rp_team.team_col);

        visuals["esp"]["players"]["user_group"]["enabled"].get_to(settings::visuals::esp::players::user_group.enabled);
        visuals["esp"]["players"]["user_group"]["pos"].get_to(settings::visuals::esp::players::user_group.pos);
        visuals["esp"]["players"]["user_group"]["team_col"].get_to(settings::visuals::esp::players::user_group.team_col);

        visuals["esp"]["players"]["weapon_name"]["enabled"].get_to(settings::visuals::esp::players::weapon_name.enabled);
        visuals["esp"]["players"]["weapon_name"]["pos"].get_to(settings::visuals::esp::players::weapon_name.pos);
        visuals["esp"]["players"]["weapon_name"]["team_col"].get_to(settings::visuals::esp::players::weapon_name.team_col);

        visuals["esp"]["players"]["distance"]["enabled"].get_to(settings::visuals::esp::players::distance.enabled);
        visuals["esp"]["players"]["distance"]["pos"].get_to(settings::visuals::esp::players::distance.pos);
        visuals["esp"]["players"]["distance"]["team_col"].get_to(settings::visuals::esp::players::distance.team_col);


        visuals["esp"]["players"]["render_distance"].get_to(settings::visuals::esp::players::render_distance);

        visuals["esp"]["players"]["health_text"]["enabled"].get_to(settings::visuals::esp::players::health_text.enabled);
        visuals["esp"]["players"]["health_text"]["pos"].get_to(settings::visuals::esp::players::health_text.pos);
        visuals["esp"]["players"]["health_text"]["team_col"].get_to(settings::visuals::esp::players::health_text.team_col);
        
        visuals["esp"]["players"]["health_bar"].get_to(settings::visuals::esp::players::health_bar);
        visuals["esp"]["players"]["health_bar_thick"].get_to(settings::visuals::esp::players::health_bar_thick);
        visuals["esp"]["players"]["armor"]["enabled"].get_to(settings::visuals::esp::players::armor.enabled);
        visuals["esp"]["players"]["armor"]["pos"].get_to(settings::visuals::esp::players::armor.pos);
        visuals["esp"]["players"]["armor"]["team_col"].get_to(settings::visuals::esp::players::armor.team_col);

        visuals["esp"]["players"]["skeleton"]["enabled"].get_to(settings::visuals::esp::players::skeleton.enabled);
        visuals["esp"]["players"]["skeleton"]["pos"].get_to(settings::visuals::esp::players::skeleton.pos);
        visuals["esp"]["players"]["skeleton"]["team_col"].get_to(settings::visuals::esp::players::skeleton.team_col);

        // И добавь цвет скелета:
        visuals["esp"]["players"]["colors"]["skeleton"].get_to(settings::visuals::esp::players::colors::skeleton);

        visuals["esp"]["players"]["friend_list"].get_to(settings::visuals::esp::players::friend_list);
        visuals["esp"]["players"]["friend_ignore_aim"].get_to(settings::visuals::esp::players::friend_ignore_aim);
        visuals["esp"]["players"]["friend_ignore_vis"].get_to(settings::visuals::esp::players::friend_ignore_vis);

        visuals["esp"]["players"]["colors"]["box"].get_to(settings::visuals::esp::players::colors::box);
        visuals["esp"]["players"]["colors"]["name"].get_to(settings::visuals::esp::players::colors::name);
        visuals["esp"]["players"]["colors"]["rp_team"].get_to(settings::visuals::esp::players::colors::rp_team);
        visuals["esp"]["players"]["colors"]["user_group"].get_to(settings::visuals::esp::players::colors::user_group);
        visuals["esp"]["players"]["colors"]["weapon_name"].get_to(settings::visuals::esp::players::colors::weapon_name);
        visuals["esp"]["players"]["colors"]["distance"].get_to(settings::visuals::esp::players::colors::distance);

        visuals["esp"]["players"]["colors"]["health_text"].get_to(settings::visuals::esp::players::colors::health_text);
        visuals["esp"]["players"]["colors"]["health_bar"].get_to(settings::visuals::esp::players::colors::health_bar);
        visuals["esp"]["players"]["colors"]["armor"].get_to(settings::visuals::esp::players::colors::armor);

        visuals["esp"]["entity"]["enable"].get_to(settings::visuals::esp::entity::enable);
        visuals["esp"]["entity"]["dormant"].get_to(settings::visuals::esp::entity::dormant);
        visuals["esp"]["entity"]["box"].get_to(settings::visuals::esp::entity::box);
        visuals["esp"]["entity"]["name"].get_to(settings::visuals::esp::entity::name);
        visuals["esp"]["entity"]["distance"].get_to(settings::visuals::esp::entity::distance);
        visuals["esp"]["entity"]["render_distance"].get_to(settings::visuals::esp::entity::render_distance);

        visuals["esp"]["entity"]["list"].get_to(settings::visuals::esp::entity::list);

        visuals["esp"]["entity"]["colors"]["box"].get_to(settings::visuals::esp::entity::colors::box);
        visuals["esp"]["entity"]["colors"]["name"].get_to(settings::visuals::esp::entity::colors::name);
        visuals["esp"]["entity"]["colors"]["distance"].get_to(settings::visuals::esp::entity::colors::distance);

        settings::visuals::chams::hide_from_capture = visuals["chams"].value("hide_from_capture", false);
        visuals["chams"]["players"]["enable"].get_to(settings::visuals::chams::players::enable);
        visuals["chams"]["players"]["ignore_walls"].get_to(settings::visuals::chams::players::ignore_walls);
        visuals["chams"]["players"]["material_type"].get_to(settings::visuals::chams::players::material_type);
        visuals["chams"]["players"]["draw_original_model"].get_to(settings::visuals::chams::players::draw_original_model);

        visuals["chams"]["entity"]["enable"].get_to(settings::visuals::chams::entity::enable);
        visuals["chams"]["entity"]["ignore_walls"].get_to(settings::visuals::chams::entity::ignore_walls);
        visuals["chams"]["entity"]["material_type"].get_to(settings::visuals::chams::entity::material_type);
        visuals["chams"]["entity"]["draw_original_model"].get_to(settings::visuals::chams::entity::draw_original_model);

        visuals["chams"]["hands"]["enable"].get_to(settings::visuals::chams::hands::enable);
        visuals["chams"]["hands"]["material_type"].get_to(settings::visuals::chams::hands::material_type);
        visuals["chams"]["hands"]["draw_original_model"].get_to(settings::visuals::chams::hands::draw_original_model);

        visuals["chams"]["colors"]["players"].get_to(settings::visuals::chams::colors::players);
        visuals["chams"]["colors"]["entity"].get_to(settings::visuals::chams::colors::entity);
        visuals["chams"]["colors"]["hands"].get_to(settings::visuals::chams::colors::hands);

        visuals["world"]["fov_changer"]["enable"].get_to(settings::visuals::world::fov_changer::enable);
        visuals["world"]["fov_changer"]["value"].get_to(settings::visuals::world::fov_changer::value);
        visuals["world"]["model_fov_changer"]["enable"].get_to(settings::visuals::world::model_fov_changer::enable);
        visuals["world"]["model_fov_changer"]["value"].get_to(settings::visuals::world::model_fov_changer::value);
        visuals["world"]["spectator_list"].get_to(settings::visuals::world::spectator_list);

        nlohmann::json& miscellaneous = json["settings"]["miscellaneous"];
        miscellaneous["globals"]["third_person"]["enable"].get_to(settings::miscellaneous::globals::third_person::enable);
        miscellaneous["globals"]["third_person"]["hotkey"]["key"].get_to(settings::miscellaneous::globals::third_person::hotkey.key);
        miscellaneous["globals"]["third_person"]["hotkey"]["type"].get_to(settings::miscellaneous::globals::third_person::hotkey.type);
        miscellaneous["globals"]["third_person"]["distance"].get_to(settings::miscellaneous::globals::third_person::distance);

        miscellaneous["globals"]["hitmarkers"]["enable"].get_to(settings::miscellaneous::globals::hitmarkers::enable);
        miscellaneous["globals"]["hitmarkers"]["visual"].get_to(settings::miscellaneous::globals::hitmarkers::visual);
        miscellaneous["globals"]["hitmarkers"]["mode"].get_to(settings::miscellaneous::globals::hitmarkers::mode);
        miscellaneous["globals"]["hitmarkers"]["hitmarker_sound"].get_to(settings::miscellaneous::globals::hitmarkers::hitmarker_sound);
        miscellaneous["globals"]["hitmarkers"]["killmarker_sound"].get_to(settings::miscellaneous::globals::hitmarkers::killmarker_sound);
        miscellaneous["globals"]["hitmarkers"]["volume"].get_to(settings::miscellaneous::globals::hitmarkers::volume);

        miscellaneous["globals"]["freecam"]["enable"].get_to(settings::miscellaneous::globals::freecam::enable);
        miscellaneous["globals"]["freecam"]["hotkey"]["key"].get_to(settings::miscellaneous::globals::freecam::hotkey.key);
        miscellaneous["globals"]["freecam"]["hotkey"]["type"].get_to(settings::miscellaneous::globals::freecam::hotkey.type);
        miscellaneous["globals"]["freecam"]["speed"].get_to(settings::miscellaneous::globals::freecam::speed);

        miscellaneous["movement"]["bhop"].get_to(settings::miscellaneous::movement::bhop);
        miscellaneous["movement"]["air_strafe"].get_to(settings::miscellaneous::movement::air_strafe);
        // В секции menu, после других настроек:
        if (menu.contains("menu_hotkey")) {
            menu["menu_hotkey"]["key"].get_to(settings::menu::menu_hotkey.key);
            menu["menu_hotkey"]["type"].get_to(settings::menu::menu_hotkey.type);
        }

        nlohmann::json& lua = json["settings"]["lua"];
        lua["miscellaneous"]["dumper"].get_to(settings::lua::miscellaneous::dumper);
        lua["miscellaneous"]["net_logger"].get_to(settings::lua::miscellaneous::net_logger);
    }
    catch (const std::exception& e)
    {

    }
}

void config_manager::save(std::string name)
{
    try
    {
        if (name.empty())
            return;

        nlohmann::json json;

        nlohmann::json& menu = json["settings"]["menu"];
        menu["custom_loading_screen"]["enable"] = settings::menu::custom_loading_screen::enable;
        menu["custom_loading_screen"]["url"] = settings::menu::custom_loading_screen::url;

        menu["styles"]["rounding"] = settings::menu::styles::rounding;
        menu["styles"]["margin"] = settings::menu::styles::margin;
        menu["styles"]["tab_padding"]["x"] = settings::menu::styles::tab_padding.x;
        menu["styles"]["tab_padding"]["y"] = settings::menu::styles::tab_padding.y;
        menu["styles"]["win_size"]["x"] = settings::menu::styles::win_size.x;
        menu["styles"]["win_size"]["y"] = settings::menu::styles::win_size.y;
        menu["styles"]["scroll_width"] = settings::menu::styles::scroll_width;
        menu["styles"]["play_sfx"] = settings::menu::styles::play_sfx;
        menu["styles"]["anim_speed"] = settings::menu::styles::anim_speed;

        menu["colors"]["window_bg"] = settings::menu::colors::window_bg;
        menu["colors"]["child_bg"] = settings::menu::colors::child_bg;
        menu["colors"]["text_inactive"] = settings::menu::colors::text_inactive;
        menu["colors"]["text"] = settings::menu::colors::text;
        menu["colors"]["selection"] = settings::menu::colors::selection;
        menu["colors"]["selection_high"] = settings::menu::colors::selection_high;
        menu["colors"]["border"] = settings::menu::colors::border;
        menu["colors"]["button"] = settings::menu::colors::button;
        menu["colors"]["button_hover"] = settings::menu::colors::button_hover;
        menu["colors"]["button_clicked"] = settings::menu::colors::button_clicked;

        nlohmann::json& aimbot = json["settings"]["aimbot"];
        aimbot["globals"]["enable"] = settings::aimbot::globals::enable;
        aimbot["globals"]["hotkey"]["key"] = settings::aimbot::globals::hotkey.key;
        aimbot["globals"]["hotkey"]["type"] = settings::aimbot::globals::hotkey.type;
        aimbot["globals"]["enable"] = settings::aimbot::globals::enable;
        aimbot["globals"]["silent"] = settings::aimbot::globals::silent;
        aimbot["globals"]["automatic_fire"] = settings::aimbot::globals::automatic_fire;
        aimbot["globals"]["penetrate_walls"] = settings::aimbot::globals::penetrate_walls;
        aimbot["globals"]["fov"] = settings::aimbot::globals::fov;
        aimbot["globals"]["hitbox"] = settings::aimbot::globals::hitbox;
        aimbot["globals"]["priority"] = settings::aimbot::globals::priority;

        aimbot["accuracy"]["predict_spread"] = settings::aimbot::accuracy::predict_spread;
        aimbot["accuracy"]["disable_recoil"] = settings::aimbot::accuracy::disable_recoil;
        aimbot["accuracy"]["disable_visual_recoil"] = settings::aimbot::accuracy::disable_visual_recoil;
        aimbot["accuracy"]["backtrack"] = settings::aimbot::accuracy::backtrack;
        aimbot["accuracy"]["smooth"] = settings::aimbot::accuracy::smooth;
        aimbot["multipoint"]["enable"]=settings::aimbot::multipoint::enable;
        aimbot["multipoint"]["scale"]=settings::aimbot::multipoint::scale;


        aimbot["visuals"]["fov"] = settings::aimbot::visuals::fov;
        aimbot["visuals"]["snaplines"] = settings::aimbot::visuals::snaplines;

        aimbot["visuals"]["backtrack"]["enable"] = settings::aimbot::visuals::backtrack::enable;
        aimbot["visuals"]["backtrack"]["material_type"] = settings::aimbot::visuals::backtrack::material_type;

        aimbot["visuals"]["colors"]["fov"] = settings::aimbot::visuals::colors::fov;
        aimbot["visuals"]["colors"]["snaplines"] = settings::aimbot::visuals::colors::snaplines;
        aimbot["visuals"]["colors"]["backtrack"] = settings::aimbot::visuals::colors::backtrack;

        nlohmann::json& antihit = json["settings"]["antihit"];
        antihit["fake_lags"]["enable"] = settings::antihit::fake_lags::enable;
        antihit["fake_lags"]["count"] = settings::antihit::fake_lags::count;
        antihit["fake_lags"]["method"] = settings::antihit::fake_lags::method;

        antihit["fake_angles"]["enable"] = settings::antihit::fake_angles::enable;
        antihit["fake_angles"]["hotkey"]["key"] = settings::antihit::fake_angles::hotkey.key;
        antihit["fake_angles"]["hotkey"]["type"] = settings::antihit::fake_angles::hotkey.type;
        antihit["fake_angles"]["yaw"] = settings::antihit::fake_angles::yaw;
        antihit["fake_angles"]["pitch"] = settings::antihit::fake_angles::pitch;
        antihit["fake_angles"]["at_target"] = settings::antihit::fake_angles::at_target;
        antihit["fake_angles"]["invert_yaw"] = settings::antihit::fake_angles::invert_yaw;
        antihit["fake_angles"]["fake_duck"] = settings::antihit::fake_angles::fake_duck;

        antihit["visuals"]["fake_model"]["enable"] = settings::antihit::visuals::fake_model::enable;
        antihit["visuals"]["fake_model"]["material_type"] = settings::antihit::visuals::fake_model::material_type;

        antihit["visuals"]["colors"]["fake_model"] = settings::antihit::visuals::colors::fake_model;

        nlohmann::json& visuals = json["settings"]["visuals"];
        visuals["bullet_tracers"]["enable"]=settings::visuals::world::bullet_tracers::enable;
        visuals["bullet_tracers"]["other_players"]=settings::visuals::world::bullet_tracers::other_players;
        visuals["bullet_tracers"]["duration"]=settings::visuals::world::bullet_tracers::duration;
        visuals["bullet_tracers"]["width"]=settings::visuals::world::bullet_tracers::width;
        visuals["bullet_tracers"]["color"]=settings::visuals::world::bullet_tracers::color;

        visuals["esp"]["players"]["enable"] = settings::visuals::esp::players::enable;
        visuals["esp"]["players"]["dormant"] = settings::visuals::esp::players::dormant;
        visuals["esp"]["players"]["box"] = settings::visuals::esp::players::box;
        visuals["esp"]["players"]["box_outline"] = settings::visuals::esp::players::box_outline;
        visuals["esp"]["players"]["box_team_col"] = settings::visuals::esp::players::box_team_col;

        visuals["esp"]["players"]["name"]["enabled"] = settings::visuals::esp::players::name.enabled;
        visuals["esp"]["players"]["name"]["pos"] = settings::visuals::esp::players::name.pos;
        visuals["esp"]["players"]["name"]["team_col"] = settings::visuals::esp::players::name.team_col;

        visuals["esp"]["players"]["rp_team"]["enabled"] = settings::visuals::esp::players::rp_team.enabled;
        visuals["esp"]["players"]["rp_team"]["pos"] = settings::visuals::esp::players::rp_team.pos;
        visuals["esp"]["players"]["rp_team"]["team_col"] = settings::visuals::esp::players::rp_team.team_col;

        visuals["esp"]["players"]["user_group"]["enabled"] = settings::visuals::esp::players::user_group.enabled;
        visuals["esp"]["players"]["user_group"]["pos"] = settings::visuals::esp::players::user_group.pos;
        visuals["esp"]["players"]["user_group"]["team_col"] = settings::visuals::esp::players::user_group.team_col;

        visuals["esp"]["players"]["weapon_name"]["enabled"] = settings::visuals::esp::players::weapon_name.enabled;
        visuals["esp"]["players"]["weapon_name"]["pos"] = settings::visuals::esp::players::weapon_name.pos;
        visuals["esp"]["players"]["weapon_name"]["team_col"] = settings::visuals::esp::players::weapon_name.team_col;
        
        visuals["esp"]["players"]["distance"]["enabled"] = settings::visuals::esp::players::distance.enabled;
        visuals["esp"]["players"]["distance"]["pos"] = settings::visuals::esp::players::distance.pos;
        visuals["esp"]["players"]["distance"]["team_col"] = settings::visuals::esp::players::distance.team_col;

        visuals["esp"]["players"]["render_distance"] = settings::visuals::esp::players::render_distance;

        visuals["esp"]["players"]["health_text"]["enabled"] = settings::visuals::esp::players::health_text.enabled;
        visuals["esp"]["players"]["health_text"]["pos"] = settings::visuals::esp::players::health_text.pos;
        visuals["esp"]["players"]["health_text"]["team_col"] = settings::visuals::esp::players::health_text.team_col;
        visuals["esp"]["players"]["health_bar"] = settings::visuals::esp::players::health_bar;
        visuals["esp"]["players"]["health_bar_thick"] = settings::visuals::esp::players::health_bar_thick;
        visuals["esp"]["players"]["armor"]["enabled"] = settings::visuals::esp::players::armor.enabled;
        visuals["esp"]["players"]["armor"]["pos"] = settings::visuals::esp::players::armor.pos;
        visuals["esp"]["players"]["armor"]["team_col"] = settings::visuals::esp::players::armor.team_col;

        visuals["esp"]["players"]["skeleton"]["enabled"] = settings::visuals::esp::players::skeleton.enabled;
        visuals["esp"]["players"]["skeleton"]["pos"] = settings::visuals::esp::players::skeleton.pos;
        visuals["esp"]["players"]["skeleton"]["team_col"] = settings::visuals::esp::players::skeleton.team_col;

        // И добавь цвет скелета:
        visuals["esp"]["players"]["colors"]["skeleton"] = settings::visuals::esp::players::colors::skeleton;

        visuals["esp"]["players"]["friend_list"] = {};
        for (const auto& [key, value] : settings::visuals::esp::players::friend_list.items())
            if (value.get<bool>())
                visuals["esp"]["players"]["friend_list"][key] = value;

        visuals["esp"]["players"]["friend_ignore_aim"] = settings::visuals::esp::players::friend_ignore_aim;
        visuals["esp"]["players"]["friend_ignore_vis"] = settings::visuals::esp::players::friend_ignore_vis;

        visuals["esp"]["players"]["colors"]["box"] = settings::visuals::esp::players::colors::box;
        visuals["esp"]["players"]["colors"]["name"] = settings::visuals::esp::players::colors::name;
        visuals["esp"]["players"]["colors"]["rp_team"] = settings::visuals::esp::players::colors::rp_team;
        visuals["esp"]["players"]["colors"]["user_group"] = settings::visuals::esp::players::colors::user_group;
        visuals["esp"]["players"]["colors"]["weapon_name"] = settings::visuals::esp::players::colors::weapon_name;
        visuals["esp"]["players"]["colors"]["distance"] = settings::visuals::esp::players::colors::distance;

        visuals["esp"]["players"]["colors"]["health_text"] = settings::visuals::esp::players::colors::health_text;
        visuals["esp"]["players"]["colors"]["health_bar"] = settings::visuals::esp::players::colors::health_bar;
        visuals["esp"]["players"]["colors"]["armor"] = settings::visuals::esp::players::colors::armor;

        visuals["esp"]["entity"]["enable"] = settings::visuals::esp::entity::enable;
        visuals["esp"]["entity"]["dormant"] = settings::visuals::esp::entity::dormant;
        visuals["esp"]["entity"]["box"] = settings::visuals::esp::entity::box;
        visuals["esp"]["entity"]["name"] = settings::visuals::esp::entity::name;
        visuals["esp"]["entity"]["distance"] = settings::visuals::esp::entity::distance;
        visuals["esp"]["entity"]["render_distance"] = settings::visuals::esp::entity::render_distance;

        visuals["esp"]["entity"]["list"] = {};

        for (const auto& [key, value] : settings::visuals::esp::entity::list.items())
            if (value.get<bool>())
                visuals["esp"]["entity"]["list"][key] = value;

        visuals["esp"]["entity"]["colors"]["box"] = settings::visuals::esp::entity::colors::box;
        visuals["esp"]["entity"]["colors"]["name"] = settings::visuals::esp::entity::colors::name;
        visuals["esp"]["entity"]["colors"]["distance"] = settings::visuals::esp::entity::colors::distance;

        visuals["chams"]["hide_from_capture"] = settings::visuals::chams::hide_from_capture;
        visuals["chams"]["players"]["enable"] = settings::visuals::chams::players::enable;
        visuals["chams"]["players"]["ignore_walls"] = settings::visuals::chams::players::ignore_walls;
        visuals["chams"]["players"]["material_type"] = settings::visuals::chams::players::material_type;
        visuals["chams"]["players"]["draw_original_model"] = settings::visuals::chams::players::draw_original_model;

        visuals["chams"]["entity"]["enable"] = settings::visuals::chams::entity::enable;
        visuals["chams"]["entity"]["ignore_walls"] = settings::visuals::chams::entity::ignore_walls;
        visuals["chams"]["entity"]["material_type"] = settings::visuals::chams::entity::material_type;
        visuals["chams"]["entity"]["draw_original_model"] = settings::visuals::chams::entity::draw_original_model;
        
        visuals["chams"]["hands"]["enable"] = settings::visuals::chams::hands::enable;
        visuals["chams"]["hands"]["material_type"] = settings::visuals::chams::hands::material_type;
        visuals["chams"]["hands"]["draw_original_model"] = settings::visuals::chams::hands::draw_original_model;

        visuals["chams"]["colors"]["players"] = settings::visuals::chams::colors::players;
        visuals["chams"]["colors"]["entity"] = settings::visuals::chams::colors::entity;
        visuals["chams"]["colors"]["hands"] = settings::visuals::chams::colors::hands;

        visuals["world"]["fov_changer"]["enable"] = settings::visuals::world::fov_changer::enable;
        visuals["world"]["fov_changer"]["value"] = settings::visuals::world::fov_changer::value;
        visuals["world"]["model_fov_changer"]["enable"] = settings::visuals::world::model_fov_changer::enable;
        visuals["world"]["model_fov_changer"]["value"] = settings::visuals::world::model_fov_changer::value;

        visuals["world"]["spectator_list"] = settings::visuals::world::spectator_list;

        nlohmann::json& miscellaneous = json["settings"]["miscellaneous"];
        miscellaneous["globals"]["third_person"]["enable"] = settings::miscellaneous::globals::third_person::enable;
        miscellaneous["globals"]["third_person"]["hotkey"]["key"] = settings::miscellaneous::globals::third_person::hotkey.key;
        miscellaneous["globals"]["third_person"]["hotkey"]["type"] = settings::miscellaneous::globals::third_person::hotkey.type;
        miscellaneous["globals"]["third_person"]["distance"] = settings::miscellaneous::globals::third_person::distance;

        miscellaneous["globals"]["hitmarkers"]["enable"] = settings::miscellaneous::globals::hitmarkers::enable;
        miscellaneous["globals"]["hitmarkers"]["visual"] = settings::miscellaneous::globals::hitmarkers::visual;
        miscellaneous["globals"]["hitmarkers"]["mode"] = settings::miscellaneous::globals::hitmarkers::mode;
        miscellaneous["globals"]["hitmarkers"]["hitmarker_sound"] = settings::miscellaneous::globals::hitmarkers::hitmarker_sound;
        miscellaneous["globals"]["hitmarkers"]["killmarker_sound"] = settings::miscellaneous::globals::hitmarkers::killmarker_sound;
        miscellaneous["globals"]["hitmarkers"]["volume"] = settings::miscellaneous::globals::hitmarkers::volume;

        miscellaneous["globals"]["freecam"]["enable"] = settings::miscellaneous::globals::freecam::enable;
        miscellaneous["globals"]["freecam"]["hotkey"]["key"] = settings::miscellaneous::globals::freecam::hotkey.key;
        miscellaneous["globals"]["freecam"]["hotkey"]["type"] = settings::miscellaneous::globals::freecam::hotkey.type;
        miscellaneous["globals"]["freecam"]["speed"] = settings::miscellaneous::globals::freecam::speed;

        menu["menu_hotkey"]["key"] = settings::menu::menu_hotkey.key;
        menu["menu_hotkey"]["type"] = settings::menu::menu_hotkey.type;

        miscellaneous["movement"]["bhop"] = settings::miscellaneous::movement::bhop;
        miscellaneous["movement"]["air_strafe"] = settings::miscellaneous::movement::air_strafe;

        nlohmann::json& lua = json["settings"]["lua"];
        lua["miscellaneous"]["dumper"] = settings::lua::miscellaneous::dumper;
        lua["miscellaneous"]["net_logger"] = settings::lua::miscellaneous::net_logger;

        std::filesystem::path dir("C:/xryak/configs");

        if (!std::filesystem::exists(dir) || !std::filesystem::is_directory(dir))
            std::filesystem::create_directories(dir);

        std::ofstream file(dir / (name + ".ftg"));
        if (!file.is_open())
            return;

        file << json.dump(4);
        file.close();
    }
    catch (const std::exception& e)
    {
        std::cout << e.what() << std::endl;
    }
}