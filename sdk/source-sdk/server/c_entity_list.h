#pragma once
#include <cstdint>

class c_entity_list
{
public:
	c_base_entity* get_entity(int index)
	{
		return memory::call_v_function<c_base_entity*(__thiscall*)(void*, int)>(this, 3)(this, index);
	}

	c_base_entity* get_entity_from_handle(const uint32_t& handle)
	{
		return memory::call_v_function<c_base_entity * (__thiscall*)(void*, const uint32_t&)>(this, 4)(this, handle);
	}

	int get_highest_entity_index()
	{
		return memory::call_v_function<int(__thiscall*)(void*)>(this, 6)(this);
	}
};
