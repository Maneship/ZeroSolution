#include "visuals.h"
#include "../../utils/performance.h"
#include "../aimbot/aimbot.h"
#include "studio.h"
#include <optional>
#include <vector>
#include <cstring>

typedef float matrix3x4_t[3][4];
struct model_t;  // forward declaration

void visuals::render_skeleton(c_base_entity* entity, float* color)
{
	if (!entity)
		return;

	// Проверка валидности draw_list
	if (!render_manager::draw_list)
		return;

	i_client_renderable* renderable = entity->get_client_renderable();
	if (!renderable)
		return;

	void* model = renderable->get_model();
	if (!model)
		return;

	studiohdr_t* studio_hdr = interfaces::model_info->get_studio_model(model);
	if (!studio_hdr)
		return;

	constexpr int max_studio_bones = 256;
	if (studio_hdr->num_bones <= 0 || studio_hdr->num_bones > max_studio_bones)
		return;
	matrix3x4_t bones[max_studio_bones];
	if (!renderable->setup_bones(bones, max_studio_bones, 256, 0))
		return;

	ImDrawList* draw_list = render_manager::draw_list;
	if (!draw_list)
		return;

	ImU32 imgui_color = ImGui::GetColorU32(ImVec4(color[0], color[1], color[2], color[3]));
	ImU32 head_color = imgui_color;

	float cube_size = 4.0f;  
	float vertical_offset = 3.0f;

	int head_bone_index = -1;
	for (int i = 0; i < studio_hdr->num_bones; i++)
	{
		mstudiobone_t* bone = studio_hdr->pBone(i);
		if (bone && bone->pszName())
		{
			const char* bone_name = bone->pszName();
			if (std::strstr(bone_name, "head") || std::strstr(bone_name, "Head"))
			{
				head_bone_index = i;
				break;
			}
		}
	}

	if (head_bone_index != -1 && head_bone_index < studio_hdr->num_bones)
	{
		matrix3x4_t& head_matrix = bones[head_bone_index];

		c_vector right(head_matrix[0][0], head_matrix[1][0], head_matrix[2][0]);  
		c_vector forward(head_matrix[0][1], head_matrix[1][1], head_matrix[2][1]);
		c_vector up(head_matrix[0][2], head_matrix[1][2], head_matrix[2][2]);    

		c_vector head_pos = c_vector(head_matrix[0][3], head_matrix[1][3], head_matrix[2][3]);

		c_vector world_up(0, 0, 1);  // Мировой вектор вверх
		c_vector offset = world_up * vertical_offset;
		c_vector cube_center = head_pos + offset;

		c_vector local_corners[8] = {
			c_vector(-cube_size, -cube_size, -cube_size), // 0: лево-назад-низ
			c_vector(cube_size, -cube_size, -cube_size), // 1: право-назад-низ
			c_vector(cube_size,  cube_size, -cube_size), // 2: право-вперед-низ
			c_vector(-cube_size,  cube_size, -cube_size), // 3: лево-вперед-низ
			c_vector(-cube_size, -cube_size,  cube_size), // 4: лево-назад-верх
			c_vector(cube_size, -cube_size,  cube_size), // 5: право-назад-верх
			c_vector(cube_size,  cube_size,  cube_size), // 6: право-вперед-верх
			c_vector(-cube_size,  cube_size,  cube_size)  // 7: лево-вперед-верх
		};

		c_vector world_corners[8];
		for (int j = 0; j < 8; j++)
		{
			world_corners[j] = cube_center +
				(right * local_corners[j].x) +
				(forward * local_corners[j].y) +
				(up * local_corners[j].z);
		}

		c_vector screen_corners[8];
		bool all_visible = true;
		ImGuiIO& io = ImGui::GetIO();

		for (int j = 0; j < 8; j++)
		{
			if (!utilities::world_to_screen(world_corners[j], &screen_corners[j]))
			{
				all_visible = false;
				break;
			}

			// Валидация координат экрана
			if (isnan(screen_corners[j].x) || isinf(screen_corners[j].x) ||
				isnan(screen_corners[j].y) || isinf(screen_corners[j].y) ||
				screen_corners[j].x < 0.f || screen_corners[j].x >= io.DisplaySize.x ||
				screen_corners[j].y < 0.f || screen_corners[j].y >= io.DisplaySize.y)
			{
				all_visible = false;
				break;
			}
		}

		if (all_visible)
		{
			// Рисуем куб головы
			draw_list->AddLine(ImVec2(screen_corners[0].x, screen_corners[0].y),
				ImVec2(screen_corners[1].x, screen_corners[1].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[1].x, screen_corners[1].y),
				ImVec2(screen_corners[5].x, screen_corners[5].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[5].x, screen_corners[5].y),
				ImVec2(screen_corners[4].x, screen_corners[4].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[4].x, screen_corners[4].y),
				ImVec2(screen_corners[0].x, screen_corners[0].y), head_color, 1.5f);

			draw_list->AddLine(ImVec2(screen_corners[2].x, screen_corners[2].y),
				ImVec2(screen_corners[3].x, screen_corners[3].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[3].x, screen_corners[3].y),
				ImVec2(screen_corners[7].x, screen_corners[7].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[7].x, screen_corners[7].y),
				ImVec2(screen_corners[6].x, screen_corners[6].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[6].x, screen_corners[6].y),
				ImVec2(screen_corners[2].x, screen_corners[2].y), head_color, 1.5f);

			draw_list->AddLine(ImVec2(screen_corners[0].x, screen_corners[0].y),
				ImVec2(screen_corners[3].x, screen_corners[3].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[1].x, screen_corners[1].y),
				ImVec2(screen_corners[2].x, screen_corners[2].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[4].x, screen_corners[4].y),
				ImVec2(screen_corners[7].x, screen_corners[7].y), head_color, 1.5f);
			draw_list->AddLine(ImVec2(screen_corners[5].x, screen_corners[5].y),
				ImVec2(screen_corners[6].x, screen_corners[6].y), head_color, 1.5f);
		}
	}

	for (int i = 0; i < studio_hdr->num_bones; i++)
	{
		mstudiobone_t* bone = studio_hdr->pBone(i);
		if (!bone || bone->parent < 0 || bone->parent >= studio_hdr->num_bones)
			continue;

		if (!(bone->flags & 256))
			continue;

		c_vector bone_pos = c_vector(bones[i][0][3], bones[i][1][3], bones[i][2][3]);
		c_vector parent_pos = c_vector(bones[bone->parent][0][3], bones[bone->parent][1][3], bones[bone->parent][2][3]);

		if ((bone_pos.x == 0 && bone_pos.y == 0 && bone_pos.z == 0) ||
			(parent_pos.x == 0 && parent_pos.y == 0 && parent_pos.z == 0))
			continue;

		c_vector screen_bone, screen_parent;
		if (utilities::world_to_screen(bone_pos, &screen_bone) &&
			utilities::world_to_screen(parent_pos, &screen_parent))
		{
			ImGuiIO& io = ImGui::GetIO();

			// Валидация координат перед отрисовкой линий скелета
			if (!isnan(screen_bone.x) && !isinf(screen_bone.x) &&
				!isnan(screen_bone.y) && !isinf(screen_bone.y) &&
				!isnan(screen_parent.x) && !isinf(screen_parent.x) &&
				!isnan(screen_parent.y) && !isinf(screen_parent.y) &&
				screen_bone.x >= 0.f && screen_bone.x < io.DisplaySize.x &&
				screen_bone.y >= 0.f && screen_bone.y < io.DisplaySize.y &&
				screen_parent.x >= 0.f && screen_parent.x < io.DisplaySize.x &&
				screen_parent.y >= 0.f && screen_parent.y < io.DisplaySize.y)
			{
				// Дополнительная проверка: отфильтровываем аномально длинные линии
				float dx = screen_bone.x - screen_parent.x;
				float dy = screen_bone.y - screen_parent.y;
				float line_length_squared = dx * dx + dy * dy;

				// Максимальная длина линии - половина диагонали экрана
				float max_length_squared = (io.DisplaySize.x * io.DisplaySize.x + io.DisplaySize.y * io.DisplaySize.y) * 0.25f;

				if (line_length_squared < max_length_squared)
				{
					draw_list->AddLine(ImVec2(screen_bone.x, screen_bone.y),
						ImVec2(screen_parent.x, screen_parent.y),
						imgui_color, 1.5f);
				}
			}
		}
	}
}

void visuals::render()
{
    performance::Scope measured(performance::Visuals);
	if (!render_manager::draw_list)
		return;

	render_manager::draw_list->_ResetForNewFrame();
	if (!interfaces::engine->is_in_game())
    { bullet_tracers::clear(); return; }

	c_base_entity* local_player = interfaces::entity_list->get_entity(interfaces::engine->get_local_player());
	if (!local_player)
    { bullet_tracers::clear(); return; }

	ImGuiIO& io = GetIO();

	// Правильная очистка draw list

	render_manager::draw_list->AddDrawCmd();

	render_manager::draw_list->PushTextureID(io.Fonts->TexID);
	render_manager::draw_list->PushClipRectFullScreen();

	c_vector origin = local_player->get_abs_origin();

	const int highest=interfaces::entity_list->get_highest_entity_index();
	for (int i = 0; (settings::visuals::esp::players::enable || settings::visuals::esp::entity::enable) && i <= highest; i++)
	{
		c_base_entity* entity = interfaces::entity_list->get_entity(i);
		if (!entity)
			continue;

		if (entity->is_player())
		{
			if (!settings::visuals::esp::players::enable)
				continue;

			if (!entity->is_alive())
				continue;

			if (!settings::visuals::esp::players::dormant && entity->is_dormant())
				continue;

			if (entity == local_player)
                continue;
            const float distance=origin.distance_to(entity->get_abs_origin());
            if (distance >= settings::visuals::esp::players::render_distance)
                continue;

			box_t box;
			if (!utilities::get_entity_box(entity, box))
				continue;

			// Дополнительная валидация box координат
			if (isnan(box.left) || isinf(box.left) ||
				isnan(box.right) || isinf(box.right) ||
				isnan(box.top) || isinf(box.top) ||
				isnan(box.bottom) || isinf(box.bottom))
				continue;

			// Проверка на разумные значения
			if (box.left >= box.right || box.bottom >= box.top)
				continue;

			player_info_s info{};
            if (settings::visuals::esp::players::friend_ignore_vis)
                interfaces::engine->get_player_info(i, &info);
            const std::string pl_name = info.name;

			if (settings::visuals::esp::players::friend_ignore_vis && !pl_name.empty() && settings::visuals::esp::players::friend_list.contains(pl_name) && settings::visuals::esp::players::friend_list[pl_name].get<bool>())
				continue;

			// offsets
			float o_l = 0.f;
			float o_t = 0.f;
			float o_r = 0.f;
			float o_b = 0.f;


			float alpha = std::clamp((settings::visuals::esp::players::render_distance - distance) / 100.f, 0.f, 1.f);
			if (alpha <= 0.0f)
				continue;

			const bool needs_team_color =
                (settings::visuals::esp::players::box && settings::visuals::esp::players::box_team_col)
                || (settings::visuals::esp::players::name.enabled && settings::visuals::esp::players::name.team_col)
                || (settings::visuals::esp::players::health_text.enabled && settings::visuals::esp::players::health_text.team_col)
                || (settings::visuals::esp::players::armor.enabled && settings::visuals::esp::players::armor.team_col)
                || (settings::visuals::esp::players::weapon_name.enabled && settings::visuals::esp::players::weapon_name.team_col)
                || (settings::visuals::esp::players::user_group.enabled && settings::visuals::esp::players::user_group.team_col)
                || (settings::visuals::esp::players::rp_team.enabled && settings::visuals::esp::players::rp_team.team_col)
                || (settings::visuals::esp::players::distance.enabled && settings::visuals::esp::players::distance.team_col)
                || (settings::visuals::esp::players::skeleton.enabled && settings::visuals::esp::players::skeleton.team_col);
            const auto team=needs_team_color?lua_utilities::get_team_col(entity):ImVec4(1,1,1,1);
            float team_col[4]={team.x,team.y,team.z,team.w};

			//PushStyleVar(ImGuiStyleVar_Alpha, alpha);

			if (settings::visuals::esp::players::box) {
				float* box_col = settings::visuals::esp::players::colors::box;
				if (settings::visuals::esp::players::box_team_col) {
					box_col = team_col;
				}
				render_manager::box(box, box_col, 1.f, settings::visuals::esp::players::box_outline);
			}

			if (settings::visuals::esp::players::health_bar) {
				float health_width = (box.right - box.left) * 0.05f;

				// Валидация координат перед отрисовкой
				if (!isnan(health_width) && !isinf(health_width) && health_width > 0.f) {
					float bar_left = box.left - health_width * 0.75f * settings::visuals::esp::players::health_bar_thick;
					float bar_right = box.left - health_width * 0.25f * settings::visuals::esp::players::health_bar_thick;

					// Проверяем что координаты в пределах экрана
					if (!isnan(bar_left) && !isinf(bar_left) && !isnan(bar_right) && !isinf(bar_right) &&
						bar_left >= 0.f && bar_right >= 0.f && bar_left < io.DisplaySize.x && bar_right < io.DisplaySize.x &&
						box.top >= 0.f && box.bottom >= 0.f && box.top < io.DisplaySize.y && box.bottom < io.DisplaySize.y) {

						render_manager::filled_rect(ImVec2(bar_left, box.bottom), ImVec2(bar_right, box.top), settings::menu::colors::window_bg, 0);

						float hpMul = std::clamp((entity->get_health() / 100.f), 0.f, 1.f);
						float hp_top = box.bottom + (box.top - box.bottom) * (1 - hpMul);

						if (!isnan(hp_top) && !isinf(hp_top) && hp_top >= 0.f && hp_top < io.DisplaySize.y) {
							render_manager::filled_rect(ImVec2(bar_left, hp_top), ImVec2(bar_right, box.top), settings::visuals::esp::players::colors::health_bar, 0);
						}

						box.left -= health_width * 0.75f * settings::visuals::esp::players::health_bar_thick;
					}
				}
			}

			if (settings::visuals::esp::players::name.enabled) {
				float* name_col = settings::visuals::esp::players::colors::name;
				if (settings::visuals::esp::players::name.team_col) {
					name_col = team_col;
				}
				render_manager::render_text(box, lua_utilities::get_name(entity), name_col, settings::visuals::esp::players::name, o_l, o_t, o_r, o_b);
			}
			if (settings::visuals::esp::players::health_text.enabled) {
				std::string hp_txt = std::to_string(entity->get_health()) + "hp";
				float* hpt_col = settings::visuals::esp::players::colors::health_text;
				if (settings::visuals::esp::players::health_text.team_col) {
					hpt_col = team_col;
				}
				render_manager::render_text(box, hp_txt.c_str(), hpt_col, settings::visuals::esp::players::health_text, o_l, o_t, o_r, o_b);
			}
			if (settings::visuals::esp::players::armor.enabled) {
				std::string hp_txt = std::to_string(lua_utilities::get_armor(entity)) + "ar";
				float* ar_col = settings::visuals::esp::players::colors::armor;
				if (settings::visuals::esp::players::armor.team_col) {
					ar_col = team_col;
				}
				render_manager::render_text(box, hp_txt.c_str(), ar_col, settings::visuals::esp::players::armor, o_l, o_t, o_r, o_b);
			}

			c_base_combat_weapon* weapon = settings::visuals::esp::players::weapon_name.enabled ? entity->get_active_weapon() : nullptr;
			if (weapon)
			{
				if (settings::visuals::esp::players::weapon_name.enabled) {
					float* wep_col = settings::visuals::esp::players::colors::weapon_name;
					if (settings::visuals::esp::players::weapon_name.team_col) {
						wep_col = team_col;
					}
					render_manager::render_text(box, lua_utilities::language_get_phrase(lua_utilities::get_weapon_print_name(weapon)), wep_col, settings::visuals::esp::players::weapon_name, o_l, o_t, o_r, o_b);
				}
			}

			if (settings::visuals::esp::players::user_group.enabled) {
				float* ug_col = settings::visuals::esp::players::colors::user_group;
				if (settings::visuals::esp::players::user_group.team_col) {
					ug_col = team_col;
				}
				render_manager::render_text(box, lua_utilities::get_user_group(entity), ug_col, settings::visuals::esp::players::user_group, o_l, o_t, o_r, o_b);
			}

			if (settings::visuals::esp::players::rp_team.enabled) {
				float* rp_col = settings::visuals::esp::players::colors::rp_team;
				if (settings::visuals::esp::players::rp_team.team_col) {
					rp_col = team_col;
				}
				render_manager::render_text(box, lua_utilities::get_team_name(entity), rp_col, settings::visuals::esp::players::rp_team, o_l, o_t, o_r, o_b);
			}

			if (settings::visuals::esp::players::distance.enabled)
			{
				std::string distance_text = std::to_string((int)distance) + "m";

				float* dist_col = settings::visuals::esp::players::colors::distance;
				if (settings::visuals::esp::players::distance.team_col) {
					dist_col = team_col;
				}

				render_manager::render_text(box, distance_text.c_str(), dist_col, settings::visuals::esp::players::distance, o_l, o_t, o_r, o_b);
			}

			// В конце блока if (entity->is_player()), после отрисовки distance
			if (settings::visuals::esp::players::skeleton.enabled)
			{
				float* skel_col = settings::visuals::esp::players::colors::skeleton;
				if (settings::visuals::esp::players::skeleton.team_col)
				{
					skel_col = team_col;
				}
				visuals::render_skeleton(entity, skel_col);
			}

			/*if (settings::visuals::esp::players::skeleton) {

			}*/

			//PopStyleVar();
		}
		else if (settings::visuals::esp::entity::enable)
		{
			if (!settings::visuals::esp::entity::dormant && entity->is_dormant())
				continue;

			std::string name = entity->get_class_name();
			if (name.empty())
				continue;

			if (!settings::visuals::esp::entity::list.contains(name) || !settings::visuals::esp::entity::list[name].get<bool>())
				continue;

			box_t box;
			if (!utilities::get_entity_box(entity, box))
				continue;

			// Дополнительная валидация box координат для entity
			if (isnan(box.left) || isinf(box.left) ||
				isnan(box.right) || isinf(box.right) ||
				isnan(box.top) || isinf(box.top) ||
				isnan(box.bottom) || isinf(box.bottom))
				continue;

			// Проверка на разумные значения
			if (box.left >= box.right || box.bottom >= box.top)
				continue;

			float offset = 0;
			float distance = origin.distance_to(entity->get_abs_origin());

			/*float alpha = std::clamp((settings::visuals::esp::entity::render_distance - distance) / 100.f, 0.f, 1.f);
			if (alpha <= 0.0f)
				continue;*/

				//PushStyleVar(ImGuiStyleVar_Alpha, alpha);

			if (settings::visuals::esp::entity::box)
				render_manager::box(box, settings::visuals::esp::entity::colors::box, 1.f, false);

			if (settings::visuals::esp::entity::distance)
			{
				std::string distance_text = std::to_string((int)distance) + "m";
				render_manager::render_text_simple(box, distance_text.c_str(), settings::visuals::esp::entity::colors::distance, offset);
			}

			if (settings::visuals::esp::entity::name)
				render_manager::render_text_simple(box, name.c_str(), settings::visuals::esp::entity::colors::name, offset);

			//PopStyleVar();
		}
	}

	ImVec2 center(io.DisplaySize.x / 2, io.DisplaySize.y / 2);

	if (settings::aimbot::visuals::snaplines && aimbot::target.entity)
	{
		c_vector pos;
		if (utilities::world_to_screen(aimbot::target.shoot_pos, &pos))
			render_manager::line(center, ImVec2(pos.x, pos.y), settings::aimbot::visuals::colors::snaplines, 1.f);
	}

	if (settings::aimbot::visuals::fov)
	{
		float screen_fov = tanf(math::deg2rad(0.5f * globals::fov)) * ((io.DisplaySize.x / io.DisplaySize.y) / (4.f / 3.f));
		float radius = tanf(math::deg2rad(settings::aimbot::globals::fov * 0.5) * 2) / screen_fov * (io.DisplaySize.x * 0.5);

		render_manager::circle(center, radius, settings::aimbot::visuals::colors::fov, 100, 1.f);
	}

    bullet_tracers::render();

	render_manager::draw_list->PopTextureID();
	render_manager::draw_list->PopClipRect();
}
