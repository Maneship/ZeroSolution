#pragma once

class c_base_combat_weapon
{
public:
	bool uses_lua()
	{
		const auto* scripted_name = memory::call_v_function<const char*(__fastcall*)(void*)>(this, 184)(this);
		return scripted_name && *scripted_name;
	}

	void push_entity()
	{
		memory::call_v_function<void(__fastcall*)(void*)>(this, 174)(this);
	}

	c_vector& get_bullet_spread()
	{
		return memory::call_v_function<c_vector & (__thiscall*)(void*)>(this, 319)(this);
	}

	const char* get_name()
	{
		return memory::call_v_function<const char* (__thiscall*)(void*)>(this, 354)(this);
	}

	const char* get_print_name()
	{
		return memory::call_v_function<const char* (__thiscall*)(void*)>(this, 355)(this);
	}

	int primary_ammo()
	{
		return *(int*)((uintptr_t)this + 0x1C28); /*m_iClip1*/
	}

	double next_primary_attack()
	{
		return *(double*)((uintptr_t)this + 0x1BD8); /*m_flNextPrimaryAttack*/
	}

	bool is_holding_tool()
	{
		char const* name = get_name();

		if (!strcmp(name, xorstr("weapon_physgun")) || !strcmp(name, xorstr("weapon_physcannon")))
			return true;

		return false;
	}

	bool is_without_spread()
	{
		char const* name = get_name();

		if (!strcmp(name, xorstr("weapon_357")) || !strcmp(name, xorstr("weapon_crossbow")) || !strcmp(name, xorstr("weapon_slam")) || !strcmp(name, xorstr("weapon_shotgun")))
			return true;

		return false;
	}

	bool can_fire()
	{
		if (primary_ammo() <= 0)
			return false;

		return true;
	}
};