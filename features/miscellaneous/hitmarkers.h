#pragma once

struct ImVec2;

namespace hitmarkers
{
    void play_sound(int sound_id);
    void add_hitmarker(ImVec2 screen_pos);
    void draw();
}
