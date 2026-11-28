#include "history.h"
#include "../../../utils/performance.h"

#include <deque>
namespace {
std::unordered_map<int, std::deque<lag_record>> records;
struct Validation {
    float now, max_unlag, correct, interval;
    bool accepts(float simulation_time) const {
        const float age=now-simulation_time;
        return std::isfinite(simulation_time) && simulation_time>0.f
            && age>=-interval && age<=max_unlag && std::isfinite(correct)
            && fabsf(correct-age)<=0.2f;
    }
};
Validation validation() {
    static auto* sv_maxunlag=interfaces::cvar->find_var("sv_maxunlag");
    const float max_unlag=sv_maxunlag?std::clamp(sv_maxunlag->get_float(),0.f,1.f):1.f;
    float correct=history::get_lerp_time();
    if(auto* channel=interfaces::engine->get_net_channel())
        correct+=channel->get_latency(0)+channel->get_latency(1);
    return {static_cast<float>(interfaces::global_vars->curtime),max_unlag,std::clamp(correct,0.f,max_unlag),static_cast<float>(interfaces::global_vars->interval_per_tick)};
}
}

//https://github.com/ValveSoftware/source-sdk-2013/blob/0d8dceea4310fde5706b3ce1c70609d72a38efdf/sp/src/game/server/gameinterface.cpp#L2802
float history::get_lerp_time()
{
	static c_con_var* sv_minupdaterate				= interfaces::cvar->find_var("sv_minupdaterate");
	static c_con_var* sv_maxupdaterate				= interfaces::cvar->find_var("sv_maxupdaterate");
	static c_con_var* cl_updaterate					= interfaces::cvar->find_var("cl_updaterate");
	static c_con_var* cl_interpolate				= interfaces::cvar->find_var("cl_interpolate");
	static c_con_var* cl_interp_ratio				= interfaces::cvar->find_var("cl_interp_ratio");
	static c_con_var* cl_interp						= interfaces::cvar->find_var("cl_interp");
	static c_con_var* sv_client_min_interp_ratio	= interfaces::cvar->find_var("sv_client_min_interp_ratio");
	static c_con_var* sv_client_max_interp_ratio	= interfaces::cvar->find_var("sv_client_max_interp_ratio");

	float lerp_time = 0.f;

	if (cl_interpolate && cl_updaterate && cl_interp_ratio && cl_interp && cl_interpolate->get_int() != 0)
	{
		int update_rate = (std::max)(cl_updaterate->get_int(), 1);
        if (sv_minupdaterate && sv_maxupdaterate)
        {
            const int lower = (std::max)(sv_minupdaterate->get_int(), 1);
            const int upper = (std::max)(sv_maxupdaterate->get_int(), lower);
            update_rate = std::clamp(update_rate, lower, upper);
        }

		float lerp_ratio = cl_interp_ratio->get_float();
		if (lerp_ratio == 0)
			lerp_ratio = 1.f;

		float lerp_amount = cl_interp->get_float();

		if (sv_client_min_interp_ratio && sv_client_max_interp_ratio && sv_client_min_interp_ratio->get_float() != -1.f)
		{
            const float lower = sv_client_min_interp_ratio->get_float();
			lerp_ratio = std::clamp(lerp_ratio, lower, (std::max)(lower, sv_client_max_interp_ratio->get_float()));
		}
		else
		{
			if (lerp_ratio == 0.f)
				lerp_ratio = 1.f;
		}

		lerp_time = max(lerp_amount, lerp_ratio / update_rate);
	}

	return lerp_time;
}

int history::estimate_server_arrive_tick()
{
	int tick = interfaces::global_vars->tick_count + 1;

	c_net_channel* net_channel = interfaces::engine->get_net_channel();
	if (net_channel)
		tick += utilities::time_to_ticks(net_channel->get_latency(1) + net_channel->get_latency(0));

	return tick;
}

bool history::is_delta_too_big(const c_vector& from, const c_vector& to)
{
	return (from - to).length_sqr() > 1600000.f;
}

bool history::can_restore_to_simulation_time(float simulation_time, bool* need_to_adjust_interp)
{
    if (need_to_adjust_interp)
        *need_to_adjust_interp = false;
    return validation().accepts(simulation_time);
}

void history::get_valid_records(int index, std::vector<lag_record>& valid)
{
    valid.clear();
    const auto it=records.find(index-1);
    if(it==records.end() || settings::aimbot::accuracy::backtrack<=0.f) return;
    auto* current_entity=interfaces::entity_list->get_entity(index);
    if (!current_entity) return;
    const void* current_model=current_entity->get_client_renderable()->get_model();
    const auto context=validation();
    for(const auto& record:it->second)
        if(record.bone_to_world && record.entity==current_entity && record.model==current_model
            && context.now-record.simulation_time<=settings::aimbot::accuracy::backtrack
            && context.accepts(record.simulation_time))
            valid.push_back(record);
}

std::vector<lag_record> history::get_valid_records(int index)
{
    std::vector<lag_record> valid;
    get_valid_records(index,valid);
    return valid;
}

bool history::get_latest_record(int index, lag_record& out_record)
{
    const auto it=records.find(index-1);
    if(it==records.end() || settings::aimbot::accuracy::backtrack<=0.f) return false;
    auto* entity=interfaces::entity_list->get_entity(index);
    if(!entity || !entity->is_player() || entity->is_dormant() || !entity->is_alive()) return false;
    const void* current_model=entity->get_client_renderable()->get_model();
    const auto context=validation();
    for(const auto& record:it->second)
        if(record.bone_to_world && record.entity==entity && record.model==current_model
            && context.now-record.simulation_time<=settings::aimbot::accuracy::backtrack
            && context.accepts(record.simulation_time)) {
            out_record=record;
            return true;
        }
    return false;
}

void history::update()
{
    performance::Scope measured(performance::History);
    if (settings::aimbot::accuracy::backtrack <= 0.f) { records.clear(); return; }
	if (!interfaces::engine->is_in_game())
		return records.clear();

    const int local_index=interfaces::engine->get_local_player();
    const float keep=std::clamp(settings::aimbot::accuracy::backtrack,0.f,1.f);
    const float dead_time=static_cast<float>(interfaces::global_vars->curtime)-keep;
	const int highest=interfaces::entity_list->get_highest_entity_index();
	for (int i = 1; i <= highest; i++)
	{
		c_base_entity* entity = interfaces::entity_list->get_entity(i);

		if (!entity || !entity->is_player() || entity->is_dormant())
        {
            records.erase(i - 1);
            continue;
        }

		if (i == local_index)
			continue;

		auto& track = records[i - 1];

		if (!entity->is_alive())
		{
			if (!track.empty())
				track.clear();

			continue;
		}

		while (!track.empty() && track.back().simulation_time < dead_time)
		{
			track.pop_back();
		}

        const float simulation_time = entity->get_simulation_time();

        if (!track.empty() && (simulation_time < track.front().simulation_time
            || is_delta_too_big(entity->get_abs_origin(), track.front().origin)))
            track.clear();

		lag_record record;
		record.arrive_time = utilities::ticks_to_time(estimate_server_arrive_tick());
		record.simulation_time = entity->get_simulation_time();
		record.origin = entity->get_abs_origin();

		void* model = entity->get_client_renderable()->get_model();
		if (!model)
			continue;

        if (!track.empty() && (track.front().entity != entity || track.front().model != model))
            track.clear();
        if (!track.empty() && track.front().simulation_time == simulation_time)
            continue;
        record.entity=entity;
        record.model=model;
		studiohdr_t* hdr = interfaces::model_info->get_studio_model(model);
		if (!hdr || hdr->num_bones <= 0 || hdr->num_bones > MAX_STUDIO_BONES)
			continue;

        record.bone_count=hdr->num_bones;
		record.bone_to_world = std::make_unique<matrix3x4[]>(hdr->num_bones);

		entity->invalidate_bone_cache();
		if (!entity->get_client_renderable()->setup_bones(record.bone_to_world.get(), hdr->num_bones, BONE_USED_BY_ANYTHING, record.simulation_time))
			continue;

		track.push_front(std::move(record));
        while (track.size() > 256) track.pop_back();
	}
}
