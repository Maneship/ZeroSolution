#pragma once

class i_client_networkable
{
public:
	bool is_dormant()
	{
		return memory::call_v_function<bool(__fastcall*)(void*)>(this, 8)(this);
	}

	int get_index()
	{
		return memory::call_v_function<int(__thiscall*)(void*)>(this, 9)(this);
	}
};
