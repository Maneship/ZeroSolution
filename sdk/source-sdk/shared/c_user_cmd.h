#pragma once
#include <cstddef>

typedef unsigned int crc32_t;

class c_user_cmd
{
public:
    uint32_t    command_number;                    //0x0000
    uint32_t    tick_count;                        //0x0004
    q_angle        view_angles;                    //0x0008
    float        forward_move;                    //0x0014
    float        side_move;                        //0x0018
    float        up_move;                        //0x001C
    uint32_t    buttons;                        //0x0020
    uint32_t    weapon_select;                    //0x0024
    uint32_t    weapon_subtype;                    //0x0028
    uint32_t    random_seed;                    //0x002C
    int16_t        mouse_x;                        //0x0030
    int16_t        mouse_y;                        //0x0032
    int8_t        has_been_predicted;                //0x0034
    int8_t        impulse;                        //0x0035
    bool        is_typing;                        //0x0036
    char        pad_0037[1];                    //0x0037
    char        buttons_pressed[5];                //0x0038
    char        pad_003D[1];                    //0x003D
    bool        is_world_clicking;                //0x003E
    char        pad_003F[1];                    //0x003F
    c_vector    world_click_direction;            //0x0040
    c_vector    motion_sensor_positions[20];    //0x004C

public:
    crc32_t get_check_sum()
    {
        using get_check_sum_fn = crc32_t(__fastcall*)(void*);
        static get_check_sum_fn get_check_sum =
            (get_check_sum_fn)memory::relative_to_absolute(
                (uintptr_t)memory::pattern_scanner(
                    xorstr("client.dll"),
                    xorstr("E8 ? ? ? ? 44 8B C8 B8 ? ? ? ?")),
                1, 5);

        if (!get_check_sum)
            throw;

        return get_check_sum(this);
    }
};

static_assert(sizeof(c_user_cmd) == 316);
static_assert(offsetof(c_user_cmd, command_number) == 0);
static_assert(offsetof(c_user_cmd, view_angles) == 8);
static_assert(offsetof(c_user_cmd, buttons) == 32);
static_assert(offsetof(c_user_cmd, impulse) == 53);
static_assert(offsetof(c_user_cmd, mouse_y) == 50);

class c_verified_user_cmd
{
public:
	void set_user_cmd(c_user_cmd* cmd)
	{
		m_cmd = *cmd;
		m_crc = cmd->get_check_sum();
	}

	c_user_cmd		m_cmd;
	crc32_t			m_crc;
};

static_assert(offsetof(c_verified_user_cmd, m_crc) == 316);
static_assert(sizeof(c_verified_user_cmd) == 320);
