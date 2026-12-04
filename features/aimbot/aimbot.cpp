 #include "aimbot.h"
#include "multipoint.h"
#include "../../utils/performance.h"
#include "penetrate_walls.h"
#include "backtrack/history.h"
#include "backtrack/lag_compensation.h"

void aimbot::smooth(c_user_cmd* cmd, q_angle& angle)
{
	if (!settings::aimbot::accuracy::smooth || settings::aimbot::globals::silent)
		return;

	angle.clamp();

	q_angle delta = angle - cmd->view_angles;
	delta.clamp();

	angle = cmd->view_angles + delta / settings::aimbot::accuracy::smooth;
}

bool aimbot::check_hitbox_group(int group) 
{
	switch (settings::aimbot::globals::hitbox) 
	{
	case 0: return group == HITGROUP_HEAD;
	case 1: return group == HITGROUP_CHEST;
	case 2: return group == HITGROUP_STOMACH;
	default: return true;
	}
}

bool aimbot::get_hit_position(c_base_entity* local_player, c_base_entity* entity, c_vector& shoot_pos, const q_angle& view_angles, const c_vector& eye_pos, const matrix3x4* bone_to_world)
{
	void* model = entity->get_client_renderable()->get_model();
	if (!model)
		return false;

	studiohdr_t* hdr = interfaces::model_info->get_studio_model(model);
	if (!hdr || hdr->num_bones <= 0 || hdr->num_bones > MAX_STUDIO_BONES)
		return false;

	mstudiohitboxset_t* hitbox_set = hdr->hitbox_set(entity->hitbox_set());
	if (!hitbox_set)
		return false;

	matrix3x4 current_bones[MAX_STUDIO_BONES];
    const matrix3x4* matrices=bone_to_world;
	if (!matrices)
	{
        matrices=current_bones;
        // Historical SetupBones can have populated the engine cache at simulation time.
        if (settings::aimbot::accuracy::backtrack > 0.f)
            entity->invalidate_bone_cache();

		if (!entity->get_client_renderable()->setup_bones(current_bones, hdr->num_bones, BONE_USED_BY_HITBOX, interfaces::global_vars->curtime))
			return false;
	}

	bool found_hitbox = false;

    // Preserve existing center priority. Extra points are tested only if no selected
    // hitbox center is reachable; the same path handles current and historical matrices.
    const int passes=settings::aimbot::multipoint::enable?2:1;
    for(int pass=0;pass<passes;++pass)
        for(int i=0;i<hitbox_set->num_hitboxes;++i)
        {
            auto* hitbox=hitbox_set->hitbox(i);
            if(!hitbox || hitbox->bone<0 || hitbox->bone>=hdr->num_bones || !check_hitbox_group(hitbox->group))
                continue;
            found_hitbox=true;
            const float mins[]={hitbox->bb_min.x,hitbox->bb_min.y,hitbox->bb_min.z};
            const float maxs[]={hitbox->bb_max.x,hitbox->bb_max.y,hitbox->bb_max.z};
            multipoint::point_set points{};
            const unsigned count=multipoint::build(mins,maxs,matrices[hitbox->bone],pass!=0,
                settings::aimbot::multipoint::scale,points);
            const unsigned first=pass==0?0:1;
            for(unsigned point=first;point<count;++point)
            {
                const c_vector candidate(points[point].x,points[point].y,points[point].z);
                const float fov=utilities::get_fov(view_angles,math::calc_angle(eye_pos,candidate));
                if(!std::isfinite(fov) || fov>settings::aimbot::globals::fov) continue;
                if(penetrate_walls::can_hit(local_player,entity,candidate))
                {
                    shoot_pos=candidate;
                    return true;
                }
            }
        }

	if (!found_hitbox)
	{
		c_vector pos = entity->get_abs_origin();
		c_vector mins = pos + entity->get_collidable()->mins();
		c_vector maxs = pos + entity->get_collidable()->maxs();
		shoot_pos = (mins + maxs) * 0.5;

        return utilities::get_fov(view_angles, math::calc_angle(eye_pos, shoot_pos)) <= settings::aimbot::globals::fov
            && penetrate_walls::can_hit(local_player, entity, shoot_pos);
	}

	return false;
}

target_info aimbot::find_best_target(c_user_cmd* cmd, c_base_entity* local_player)
{
	target_info target;
	priority_info& priority = target.priority_info;

	q_angle view_angles = cmd->view_angles;
	c_vector origin = local_player->get_abs_origin();

	c_vector eye_pos;
	local_player->get_eye_position(eye_pos);

    std::vector<lag_record> valid_records;
	const int highest=interfaces::entity_list->get_highest_entity_index();
	for (int i = 1; i <= highest; i++)
	{
		c_base_entity* entity = interfaces::entity_list->get_entity(i);

		if (!entity || !entity->is_player() || !entity->is_alive() || entity->is_dormant() || entity == local_player)
			continue;

        const float health = entity->get_health();
        // A strictly worse primary priority cannot win regardless of visibility.
        if (settings::aimbot::globals::priority == 2 && health > priority.health)
            continue;
        auto evaluate = [&](float simulation_time, const c_vector& candidate_origin, const matrix3x4* bones, bool historical)
        {
            const float distance = origin.distance_to(candidate_origin);
            if (settings::aimbot::globals::priority == 1 && distance > priority.distance)
                return;
            c_vector shoot_pos;
            if (!get_hit_position(local_player, entity, shoot_pos, view_angles, eye_pos, bones))
                return;
            const auto angle = math::calc_angle(eye_pos, shoot_pos);
            const float fov = utilities::get_fov(view_angles, angle);
            if (!std::isfinite(fov) || fov > settings::aimbot::globals::fov)
                return;
            bool worse = false;
            switch (settings::aimbot::globals::priority)
            {
            case 0: worse = fov >= priority.fov; break;
            case 1: worse = distance > priority.distance || (distance == priority.distance && fov >= priority.fov); break;
            case 2: worse = health > priority.health || (health == priority.health && fov >= priority.fov); break;
            }
            if (worse) return;
            priority.fov = fov;
            priority.distance = distance;
            priority.health = health;
            target.entity = entity;
            target.shoot_pos = shoot_pos;
            target.shoot_angle = angle;
            target.simulation_time = simulation_time;
            target.historical = historical;
        };
        evaluate(static_cast<float>(entity->get_simulation_time()), entity->get_abs_origin(), nullptr, false);
        if (settings::aimbot::accuracy::backtrack > 0.f)
        {
            history::get_valid_records(i, valid_records);
            for (const auto& record : valid_records)
                evaluate(record.simulation_time, record.origin, record.bone_to_world.get(), true);
        }
	}

	return target;
}

void aimbot::run(c_user_cmd* cmd)
{
    performance::Scope measured(performance::Aim);
	target = {};

	if (!settings::aimbot::globals::enable)
		return;

	c_base_entity* local_player = interfaces::entity_list->get_entity(interfaces::engine->get_local_player());
	if (!local_player || !local_player->is_alive())
		return;

	c_base_combat_weapon* weapon = local_player->get_active_weapon();
	if (!weapon || !weapon->can_fire() || weapon->is_holding_tool())
		return;

    if (settings::menu::opened || cmd->is_typing || cmd->is_world_clicking || !settings::aimbot::globals::hotkey.check())
        return;
    if (weapon->next_primary_attack() > interfaces::global_vars->curtime)
        return;
    target = find_best_target(cmd, local_player);
    if (!target.entity) return;

	smooth(cmd, target.shoot_angle);

	cmd->view_angles = target.shoot_angle;

	if (!settings::aimbot::globals::silent)
		interfaces::engine->set_view_angles(target.shoot_angle);

	if (settings::aimbot::globals::automatic_fire)
		cmd->buttons |= IN_ATTACK;
	if (target.historical && settings::aimbot::accuracy::backtrack && (cmd->buttons & IN_ATTACK)
		&& history::can_restore_to_simulation_time(target.simulation_time))
		cmd->tick_count = utilities::time_to_ticks(target.simulation_time + history::get_lerp_time());

}
