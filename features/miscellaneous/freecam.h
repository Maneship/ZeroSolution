#pragma once

class c_user_cmd;

namespace freecam
{
    void handle(c_user_cmd* cmd);
    bool is_active();
    class c_vector get_origin();
    class c_vector get_angles();
}
