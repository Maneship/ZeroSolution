#pragma once
#include <cstddef>

// Layout verified against client.dll Lua CurTime, FrameTime and engine timing accessors.
class c_global_vars
{
public:
    float realtime;                 // 0x00
    int framecount;                 // 0x04
    float absoluteframetime;        // 0x08
    char pad_000c[4];
    double curtime;                 // 0x10
    float frametime;                // 0x18
    int max_clients;                // 0x1c
    int tick_count;                 // 0x20
    char pad_0024[4];
    double interval_per_tick;       // 0x28
};

static_assert(offsetof(c_global_vars, curtime) == 0x10);
static_assert(offsetof(c_global_vars, frametime) == 0x18);
static_assert(offsetof(c_global_vars, max_clients) == 0x1c);
static_assert(offsetof(c_global_vars, tick_count) == 0x20);
static_assert(offsetof(c_global_vars, interval_per_tick) == 0x28);
