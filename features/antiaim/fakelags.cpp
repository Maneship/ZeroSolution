#include "fakelags.h"

bool fakelags::run(c_user_cmd* cmd)
{
	/*
	std::cout << "[fakelags::run][TIME] " << interfaces::global_vars->absoluteframetime << " | " << interfaces::global_vars->curtime << " | " << interfaces::global_vars->framecount << std::endl;
	std::cout << "[fakelags::run][TIME] " << interfaces::global_vars->frametime << " | " << interfaces::global_vars->interpolation_amount << " | " << interfaces::global_vars->interval_per_tick << std::endl;
	std::cout << "[fakelags::run][TIME] " << interfaces::global_vars->max_clients << " | " << interfaces::global_vars->network_protocol << " | " << interfaces::global_vars->network_protocol << std::endl;
	std::cout << "[fakelags::run][TIME] " << interfaces::global_vars->realtime << " | " << interfaces::global_vars->remote_client << " | " << interfaces::global_vars->sim_ticks_this_frame << " | " << interfaces::global_vars->tick_count << std::endl;
	*/
	c_base_entity* local_player = interfaces::entity_list->get_entity(interfaces::engine->get_local_player());
	if (!local_player || !local_player->is_alive())
		return true;

	if (settings::antihit::fake_angles::fake_duck && cmd->buttons & IN_DUCK && local_player->get_flags() & FL_ONGROUND)
	{
		if (cmd->command_number & 1)
		{
			cmd->buttons &= ~IN_DUCK;
			return false;
		}

		return true;
	}

	if (!settings::antihit::fake_lags::enable || cmd->buttons & IN_ATTACK)
		return true;

	const int limit = std::clamp(settings::antihit::fake_lags::count, 1, 14);
	if (choked_commands && *choked_commands < limit)
	{
        switch (settings::antihit::fake_lags::method) 
        {
        case 0:
            if (local_player->get_flags() & FL_ONGROUND)
                return false;
            break;
		case 1:
			if (!(local_player->get_flags() & FL_ONGROUND))
				return false;
			break;
        case 2:
            if (local_player->get_velocity().length_2d() > 50.f)
                return false;
            break;
        case 3:
            if (local_player->get_velocity().length_2d() < 50.f)
                return false;
            break;
        case 4:
            return false;
        default:
            break;
        }
	}

	return true;
}

//https://www.unknowncheats.me/forum/garry-s-mod/615861-cusercmd-createmove-fakelag-x64.html
void fakelags::apply(bool send_packet)
{
    auto* opcode = static_cast<uint8_t*>(fakelags::p_send_packet);
    if (!opcode || (*opcode != 0x84 && *opcode != 0x85))
        throw std::runtime_error("Invalid send-packet branch");

    const uint8_t desired = send_packet ? 0x84 : 0x85;
    if (*opcode == desired)
        return;

    DWORD old_protect;
    if (!VirtualProtect(opcode, 1, PAGE_EXECUTE_READWRITE, &old_protect))
        throw std::runtime_error("VirtualProtect failed for send-packet branch");
    *opcode = desired;
    FlushInstructionCache(GetCurrentProcess(), opcode, 1);
    DWORD ignored;
    if (!VirtualProtect(opcode, 1, old_protect, &ignored))
        throw std::runtime_error("Failed to restore send-packet protection");
}

void fakelags::init()
{
    auto* branch = memory::pattern_scanner(xorstr("engine.dll"),
        xorstr("40 84 FF 0F 84 F7 00 00 00 8B 05 ? ? ? ? 48 8D 4D 90"));
    if (!branch)
        throw std::runtime_error("Send-packet branch not found");
    fakelags::p_send_packet = branch + 4;
    choked_commands = reinterpret_cast<const int*>(memory::relative_to_absolute(
        reinterpret_cast<uintptr_t>(branch + 9), 2, 6));
}
