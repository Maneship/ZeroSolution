#include "bullet_tracers.h"
#include "../../hooks/hooks.h"
#include "tracer_geometry.h"
#include <array>
#include <chrono>
#include <cstring>

namespace
{
    using clock_type=std::chrono::steady_clock;
    struct segment { c_vector start,end; clock_type::time_point born; unsigned command; bool local; };
    std::array<segment,256> segments;
    size_t segment_count=0,next_overwrite=0;
    std::mutex segment_mutex;
    bool hooks_ready=false;
    uintptr_t fire_address=0;
    void(__fastcall* original_fire)(c_base_entity*,const void*)=nullptr;
    void(__fastcall* original_trace)(i_engine_trace*,const ray_t&,unsigned,i_trace_filter*,trace_t*)=nullptr;

    struct fire_context { bool active=false,local=false,has_muzzle=false; c_vector muzzle; unsigned command=0; };
    thread_local fire_context current_fire;
    struct restore_context
    {
        fire_context saved=current_fire;
        ~restore_context() { current_fire=saved; }
    };

    bool finite(const c_vector& point)
    {
        return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
    }

    void remember(const c_vector& start,const c_vector& end)
    {
        if(!finite(start)||!finite(end)||(end-start).length_sqr()<1.f) return;
        const auto now=clock_type::now();
        std::lock_guard<std::mutex> guard(segment_mutex);
        // Predicted/replayed traces and hull/ray duplicates should not stack identical lines.
        for(size_t i=0;i<segment_count;++i)
        {
            const auto& old=segments[i];
            const float age=std::chrono::duration<float>(now-old.born).count();
            if(old.local==current_fire.local && age<.1f
                && (old.start-start).length_sqr()<.01f && (old.end-end).length_sqr()<.01f
                && (current_fire.local ? old.command==current_fire.command : age<.005f)) return;
        }
        const segment value{start,end,now,current_fire.command,current_fire.local};
        if(segment_count<segments.size()) segments[segment_count++]=value;
        else { segments[next_overwrite]=value; next_overwrite=(next_overwrite+1)%segments.size(); }
    }

    bool muzzle_position(c_base_entity* local,c_vector& position)
    {
        auto* model=interfaces::entity_list->get_entity_from_handle(local->get_view_model());
        if(!model) return false;
        auto* renderable=model->get_client_renderable();
        if(!renderable || !renderable->get_model()) return false;
        // client.dll SHA256 dda3f6b7ad831f2b9d46cc963f1aa427f0f8e21612797fc186afbb33c4a0bbba:
        // LookupAttachment Lua wrapper RVA 0x11D3E0 -> renderable slot 35.
        // GetAttachment helper RVA 0x111160 -> renderable slot 37(index,position,angles).
        const int index=memory::call_v_function<int(__fastcall*)(void*,const char*)>(renderable,35)(renderable,"muzzle");
        if(index<=0) return false;
        q_angle angles;
        return memory::call_v_function<bool(__fastcall*)(void*,int,c_vector&,q_angle&)>(renderable,37)
            (renderable,index,position,angles) && finite(position);
    }

    void __fastcall capture_fire(c_base_entity* shooter,const void* info)
    {
        restore_context restore;
        current_fire={};
        if(hooks_ready && settings::visuals::world::bullet_tracers::enable && shooter && info
            && interfaces::engine->is_in_game())
        {
            auto* local=interfaces::entity_list->get_entity(interfaces::engine->get_local_player());
            // FireBulletsInfo_t::m_pAttacker +0x48, verified in Lua FireBullets RVA 0x110490.
            c_base_entity* attacker=nullptr;
            std::memcpy(&attacker,static_cast<const unsigned char*>(info)+0x48,sizeof(attacker));
            const bool own=local && (shooter==local || attacker==local);
            auto* actor=attacker?attacker:shooter;
            if(local && (own || (settings::visuals::world::bullet_tracers::other_players && actor->is_player())))
            {
                current_fire.active=true;
                current_fire.local=own;
                current_fire.command=own?globals::last_cmd.command_number:0;
                if(own && !interfaces::input->camera_in_third_person)
                    current_fire.has_muzzle=muzzle_position(local,current_fire.muzzle);
            }
        }
        original_fire(shooter,info);
    }

    void __fastcall capture_trace(i_engine_trace* self,const ray_t& ray,unsigned mask,i_trace_filter* filter,trace_t* result)
    {
        const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
        original_trace(self,ray,mask,filter,result);
        // Only capture TraceRay calls directly inside native FireBullets. Aim, visibility,
        // camera, prediction, and physics traces cannot create a bullet tracer.
        // Verified return RVAs: 0x17046C, 0x17061C, 0x1708B2; mask 0x46004003.
        if(!current_fire.active || !result || mask!=0x46004003u || result->all_solid
            || caller<fire_address || caller>=fire_address+0x1EED) return;
        c_vector start=result->start;
        if(current_fire.has_muzzle && (start-current_fire.muzzle).length_sqr()<4096.f)
            start=current_fire.muzzle;
        remember(start,result->end);
    }

    bool project_segment(const segment& value,ImVec2& start,ImVec2& end)
    {
        const auto& matrix=globals::world_to_screen;
        const auto transform=[&](const c_vector& p) {
            return tracer_geometry::clip_point{
                matrix.m[0][0]*p.x+matrix.m[0][1]*p.y+matrix.m[0][2]*p.z+matrix.m[0][3],
                matrix.m[1][0]*p.x+matrix.m[1][1]*p.y+matrix.m[1][2]*p.z+matrix.m[1][3],
                matrix.m[3][0]*p.x+matrix.m[3][1]*p.y+matrix.m[3][2]*p.z+matrix.m[3][3]};
        };
        auto a=transform(value.start),b=transform(value.end);
        if(!tracer_geometry::clip(a,b)) return false;
        const auto size=ImGui::GetIO().DisplaySize;
        start={(a.x/a.w+1.f)*size.x*.5f,(1.f-a.y/a.w)*size.y*.5f};
        end={(b.x/b.w+1.f)*size.x*.5f,(1.f-b.y/b.w)*size.y*.5f};
        return true;
    }
}

void bullet_tracers::initialize()
{
    // Native C_BaseEntity::FireBullets RVA 0x16F9D0, same client build as above.
    // Exact 40-byte prologue was verified unique in the current DLL using IDA.
    auto* fire=memory::pattern_scanner("client.dll",
        "48 89 4C 24 08 55 53 56 57 41 54 48 8D AC 24 50 FB FF FF 48 81 EC B0 05 00 00 0F 10 02 45 33 E4 48 8B F9 0F 10 4A 10 48");
    if(!fire) { OutputDebugStringA("Zero: bullet tracer FireBullets signature unavailable\n"); return; }
    fire_address=reinterpret_cast<uintptr_t>(fire);
    if(!min_hook.create_hook(fire,reinterpret_cast<void*>(&capture_fire),reinterpret_cast<void**>(&original_fire)))
        throw std::runtime_error("Bullet tracer FireBullets hook failed");
    auto* trace=reinterpret_cast<void*>(memory::get_virtual(reinterpret_cast<void***>(interfaces::engine_trace),4));
    if(!min_hook.create_hook(trace,reinterpret_cast<void*>(&capture_trace),reinterpret_cast<void**>(&original_trace)))
        throw std::runtime_error("Bullet tracer TraceRay hook failed");
    hooks_ready=true;
}

bool bullet_tracers::available() { return hooks_ready; }

void bullet_tracers::clear()
{
    std::lock_guard<std::mutex> guard(segment_mutex);
    segment_count=next_overwrite=0;
}

void bullet_tracers::render()
{
    namespace config=settings::visuals::world::bullet_tracers;
    if(!hooks_ready || !config::enable || !interfaces::engine->is_in_game()) { clear(); return; }
    const float duration=std::isfinite(config::duration)?std::clamp(config::duration,.1f,5.f):1.5f;
    const float width=std::isfinite(config::width)?std::clamp(config::width,.5f,5.f):1.5f;
    const auto now=clock_type::now();
    std::array<segment,256> snapshot;
    size_t count=0;
    {
        std::lock_guard<std::mutex> guard(segment_mutex);
        for(size_t i=0;i<segment_count;++i)
            if(std::chrono::duration<float>(now-segments[i].born).count()<duration
                && (segments[i].local || config::other_players)) snapshot[count++]=segments[i];
        std::copy_n(snapshot.begin(),count,segments.begin());
        segment_count=count;
        next_overwrite=0;
    }
    for(size_t i=0;i<count;++i)
    {
        ImVec2 start,end;
        if(!project_segment(snapshot[i],start,end)) continue;
        const float age=std::chrono::duration<float>(now-snapshot[i].born).count();
        const float fade=std::clamp((duration-age)/(std::min)(duration,.4f),0.f,1.f);
        const auto color=ImGui::ColorConvertFloat4ToU32(ImVec4(config::color[0],config::color[1],config::color[2],config::color[3]*fade));
        render_manager::draw_list->AddLine(start,end,color,width);
    }
}
