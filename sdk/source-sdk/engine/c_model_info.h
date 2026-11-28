#pragma once
#include <cstddef>
#include <cstdint>

struct model_render_info_t
{
    c_vector				origin;
    q_angle				    angles;
    i_client_renderable*    renderable;
    const void*             model;
    const matrix3x4*        model_to_world;
    const matrix3x4*        lighting_offset;
    const c_vector*         lighting_origin;
    int					    flags;
    int					    entity_index;
    int					    skin;
    int					    body;
    int					    hitbox_set;
    uint16_t                instance;

    model_render_info_t()
    {
        model_to_world = NULL;
        lighting_offset = NULL;
        lighting_origin = NULL;
    }
};

static_assert(offsetof(model_render_info_t, model) == 32);
static_assert(offsetof(model_render_info_t, flags) == 64);
static_assert(offsetof(model_render_info_t, entity_index) == 68);
static_assert(offsetof(model_render_info_t, instance) == 84);
static_assert(sizeof(model_render_info_t) == 88);

class c_model_info
{
public:
	studiohdr_t* get_studio_model(void* model)
	{
		return memory::call_v_function<studiohdr_t*(__thiscall*)(void*, void*)>(this, 28)(this, model);
	}
};