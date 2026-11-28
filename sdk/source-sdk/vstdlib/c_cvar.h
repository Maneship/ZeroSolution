#pragma once
#include <cstddef>

class c_con_var
{
public:
	char			pad_0000[8];
	void*			next_con_var;
	bool			registered;
	char			pad_0014[4];
	char*			name;
	char*			help_string;
	unsigned int	flags;
	char			pad_002C[12];
	c_con_var*		parent;
	char*			default_value;
	char*			string_value;
	unsigned int	string_lenght;
	float           float_value;
	int             int_value;

public:
	float get_float()
	{
		return parent->float_value;
	}

	int get_int()
	{
		return parent->int_value;
	}
	void set_value(const char* value)
	{
		auto* iconvar = reinterpret_cast<unsigned char*>(this) + 48;
		memory::call_v_function<void(__fastcall*)(void*, const char*)>(iconvar, 2)(iconvar, value);
	}
	void set_value(float value)
	{
		auto* iconvar = reinterpret_cast<unsigned char*>(this) + 48;
		memory::call_v_function<void(__fastcall*)(void*, float)>(iconvar, 1)(iconvar, value);
	}
	void set_value(int value)
	{
		auto* iconvar = reinterpret_cast<unsigned char*>(this) + 48;
		memory::call_v_function<void(__fastcall*)(void*, int)>(iconvar, 0)(iconvar, value);
	}
};

// vstdlib.dll: ConVar constructor RVA 0xF4B0, IConVar vtable RVA 0x37DA8.
static_assert(offsetof(c_con_var, parent) == 56);
static_assert(offsetof(c_con_var, string_value) == 72);
static_assert(offsetof(c_con_var, float_value) == 84);
static_assert(offsetof(c_con_var, int_value) == 88);

class c_cvar
{
public:
	c_con_var* find_var(const char* var_name)
    {
        return memory::call_v_function<c_con_var*(__thiscall*)(void*, const char*)>(this, 12)(this, var_name);
    }
};
