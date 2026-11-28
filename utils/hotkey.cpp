#include "hotkey.h"
#include "utilities.h"
#include <winuser.h>

bool hotkey_t::check()
{
    if (key == ImGuiKey_None || type == always_on)
        return true;
    if (!ImGui::GetCurrentContext())
        return false;
    const bool down = ImGui::IsKeyDown(key);
    const bool pressed = down && !was_down;
    was_down = down;
    switch (type)
    {
    case always_on:
        return true;

    case hold:
        return down;

    case toggle:
    {
        if (pressed)
            toggle_state = !toggle_state;

        return toggle_state;
    }

    case force_disable:
        return !down;
    }

    return false;
}
