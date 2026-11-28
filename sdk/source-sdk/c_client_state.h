#pragma once
#include <cstddef>

class c_client_state
{
public:
    char pad_0000[0x20b74];
    int last_out_going_command; // 0x20b74
    int choked_commands;        // 0x20b78
};

static_assert(offsetof(c_client_state, last_out_going_command) == 0x20b74);
static_assert(offsetof(c_client_state, choked_commands) == 0x20b78);
