#include "hitmarkers.h"
#include "../../sdk/interfaces.h"
#include "../../settings.h"
#include <chrono>
#include <vector>
#include <deque>

namespace hitmarkers
{
    struct hitmarker_t {
        std::chrono::steady_clock::time_point time;
        ImVec2 position;
        float alpha;
    };

    std::vector<hitmarker_t> active_hitmarkers;

    // Очередь звуков для предотвращения обрывов
    struct sound_queue_t {
        int sound_id;
        std::chrono::steady_clock::time_point time;
    };
    std::deque<sound_queue_t> sound_queue;
    std::chrono::steady_clock::time_point last_sound_time;
    const int sound_delay_ms = 50; // Минимальная задержка между звуками

    void play_sound(int sound_id)
    {
        if (sound_id == 0) return;

        // Расширенный список звуков
        const char* sound_paths[] = {
            "",                             // 0 - нет звука
            "buttons/button14.wav",         // 1
            "buttons/button15.wav",         // 2
            "buttons/button17.wav",         // 3
            "buttons/button9.wav",          // 4
            "buttons/button10.wav",         // 5
            "buttons/lightswitch2.wav",     // 6
            "buttons/bell1.wav",            // 7
            "weapons/fx/nearmiss/bulletltor03.wav", // 8
            "physics/metal/metal_box_impact_bullet1.wav" // 9
        };

        if (sound_id > 0 && sound_id < 10)
        {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_sound_time).count();

            // Если прошло достаточно времени, воспроизводим сразу
            if (elapsed >= sound_delay_ms)
            {
                float volume = (settings::miscellaneous::globals::hitmarkers::volume < 0.0f) ? 0.0f : ((settings::miscellaneous::globals::hitmarkers::volume > 1.0f) ? 1.0f : settings::miscellaneous::globals::hitmarkers::volume);

                std::string command = "playvol " + std::string(sound_paths[sound_id]) + " " + std::to_string(volume);
                interfaces::engine->client_cmd_unrestricted(command.c_str());

                last_sound_time = now;
            }
            else
            {
                // Добавляем в очередь
                sound_queue.push_back({sound_id, now});
            }
        }
    }

    void process_sound_queue()
    {
        if (sound_queue.empty())
            return;

        auto now = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_sound_time).count();

        if (elapsed >= sound_delay_ms)
        {
            auto& queued = sound_queue.front();

            const char* sound_paths[] = {
                "",
                "buttons/button14.wav",
                "buttons/button15.wav",
                "buttons/button17.wav",
                "buttons/button9.wav",
                "buttons/button10.wav",
                "buttons/lightswitch2.wav",
                "buttons/bell1.wav",
                "weapons/fx/nearmiss/bulletltor03.wav",
                "physics/metal/metal_box_impact_bullet1.wav"
            };

            if (queued.sound_id > 0 && queued.sound_id < 10)
            {
                float volume = (settings::miscellaneous::globals::hitmarkers::volume < 0.0f) ? 0.0f : ((settings::miscellaneous::globals::hitmarkers::volume > 1.0f) ? 1.0f : settings::miscellaneous::globals::hitmarkers::volume);

                std::string command = "playvol " + std::string(sound_paths[queued.sound_id]) + " " + std::to_string(volume);
                interfaces::engine->client_cmd_unrestricted(command.c_str());

                last_sound_time = now;
            }

            sound_queue.pop_front();
        }
    }

    void add_hitmarker(ImVec2 screen_pos)
    {
        if (!settings::miscellaneous::globals::hitmarkers::visual)
            return;

        hitmarker_t marker;
        marker.time = std::chrono::steady_clock::now();

        if (settings::miscellaneous::globals::hitmarkers::mode == 1)
        {
            // Screen center mode
            int width, height;
            interfaces::engine->get_screen_size(width, height);
            marker.position = ImVec2(width / 2.0f, height / 2.0f);
        }
        else
        {
            // Hit position mode
            marker.position = screen_pos;
        }

        marker.alpha = 1.0f;
        active_hitmarkers.push_back(marker);
    }

    void draw()
    {
        if (!settings::miscellaneous::globals::hitmarkers::enable)
            return;

        // Обрабатываем очередь звуков
        process_sound_queue();

        auto now = std::chrono::steady_clock::now();
        ImDrawList* draw_list = ImGui::GetBackgroundDrawList();

        for (auto it = active_hitmarkers.begin(); it != active_hitmarkers.end();)
        {
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - it->time).count();

            if (elapsed > 1000)
            {
                it = active_hitmarkers.erase(it);
                continue;
            }

            it->alpha = 1.0f - (elapsed / 1000.0f);

            ImU32 color = ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, it->alpha));
            float size = 10.0f;

            draw_list->AddLine(
                ImVec2(it->position.x - size, it->position.y - size),
                ImVec2(it->position.x - size / 3, it->position.y - size / 3),
                color, 2.0f
            );
            draw_list->AddLine(
                ImVec2(it->position.x + size, it->position.y - size),
                ImVec2(it->position.x + size / 3, it->position.y - size / 3),
                color, 2.0f
            );
            draw_list->AddLine(
                ImVec2(it->position.x - size, it->position.y + size),
                ImVec2(it->position.x - size / 3, it->position.y + size / 3),
                color, 2.0f
            );
            draw_list->AddLine(
                ImVec2(it->position.x + size, it->position.y + size),
                ImVec2(it->position.x + size / 3, it->position.y + size / 3),
                color, 2.0f
            );

            ++it;
        }
    }
}
