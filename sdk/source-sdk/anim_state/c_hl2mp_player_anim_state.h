#pragma once

class c_animation_layer
{
public:
    int     sequence;
    float   prev_cycle;
    float   weight;
    int     order;

    float   playback_rate;
    float   cycle;

    float   layer_animtime;
    float   layer_fade_outtime;
    float   blend_in;
    float   blend_out;

    bool    client_blend;
};

struct gesture_slot_t
{
    int                 gesture_slot;
    int                 activity;
    bool                auto_kill;
    bool                active;
    c_animation_layer*  animation_layer;
};

struct debug_player_anim_data_t
{
    float       speed;
    float       aim_pitch;
    float       aim_yaw;
    float       body_height;
    c_vector_2d move_yaw;

    void init()
    {
        speed = 0.0f;
        aim_pitch = 0.0f;
        aim_yaw = 0.0f;
        body_height = 0.0f;
    }
};

struct multi_player_pose_data_t
{
    int move_x;
    int move_y;
    int aim_yaw;
    int aim_pitch;
    int body_height;
    int move_yaw;
    int move_scale;

    float estimate_yaw;
    float last_aim_turn_time;

    void init()
    {
        move_x = 0;
        move_y = 0;
        aim_yaw = 0;
        aim_pitch = 0;
        body_height = 0;
        move_yaw = 0;
        move_scale = 0;
        estimate_yaw = 0.0f;
        last_aim_turn_time = 0.0f;
    }
};

// client.dll allocates and frees 336 bytes for CHL2MPPlayerAnimState.
// The game owns the internal fields; callers use its virtual methods.
class c_hl2mp_player_anim_state : public c_multiplayer_anim_state
{
private:
    alignas(void*) unsigned char storage[336];
};

static_assert(sizeof(c_hl2mp_player_anim_state) == 336);
