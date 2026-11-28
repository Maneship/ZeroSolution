#include "../../sdk/interfaces.h"
#include "../../sdk/source-sdk/entity/c_base_entity.h"
#include "../../utils/utilities.h"
#include "freecam.h"
#include "../../settings.h"

namespace freecam
{
    static bool active = false;
    static c_vector stored_origin;
    static q_angle stored_angles;

    bool is_active()
    {
        return active && settings::miscellaneous::globals::freecam::enable;
    }

    c_vector get_origin()
    {
        return stored_origin;
    }

    q_angle get_angles()
    {
        return stored_angles;
    }

    void handle(c_user_cmd* cmd)
    {
        if (!interfaces::engine->is_in_game())
        {
            active = false;
            return;
        }

        c_base_entity* local = interfaces::entity_list->get_entity(interfaces::engine->get_local_player());
        if (!local || !local->is_alive())
        {
            active = false;
            return;
        }

        const bool requested = settings::miscellaneous::globals::freecam::enable
            && settings::miscellaneous::globals::freecam::hotkey.check();
        if (requested && !active)
        {
            stored_origin = globals::view_origin;
            interfaces::engine->get_view_angles(stored_angles);
        }
        active = requested;
        if (!active)
            return;

        float speed = settings::miscellaneous::globals::freecam::speed;

        c_vector forward, right, up;
        math::angle_to_vectors(cmd->view_angles, forward, right, up);

        if (cmd->buttons & IN_FORWARD)
            stored_origin += forward * speed;
        if (cmd->buttons & IN_BACK)
            stored_origin -= forward * speed;
        if (cmd->buttons & IN_MOVERIGHT)
            stored_origin += right * speed;
        if (cmd->buttons & IN_MOVELEFT)
            stored_origin -= right * speed;
        if (cmd->buttons & IN_JUMP)
            stored_origin += up * speed;
        if (cmd->buttons & IN_DUCK)
            stored_origin -= up * speed;

        stored_angles = cmd->view_angles;

        cmd->buttons = 0;
        cmd->forward_move = 0;
        cmd->side_move = 0;
        cmd->up_move = 0;
    }
}
