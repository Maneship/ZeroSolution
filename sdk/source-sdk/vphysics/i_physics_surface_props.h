#pragma once
#include <cstddef>
#include <cstdint>

class surface_data_t
{
public:
    char        pad_0000[72];
    uint16_t    material;
};

static_assert(offsetof(surface_data_t, material) == 0x48);

class i_physics_surface_props
{
public:
    surface_data_t* get_surface_data(int surface_data_index)
    {
        return memory::call_v_function<surface_data_t * (__thiscall*)(void*, int)>(this, 5)(this, surface_data_index);
    }
};