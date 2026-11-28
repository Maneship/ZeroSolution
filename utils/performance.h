#pragma once
#include <Windows.h>
#include <algorithm>
#include <atomic>
#include <array>
#include <chrono>
#include <cstdio>
#include <string>

namespace performance {
enum Stage { Aim, Visuals, History, Animation, ExtraScene, Count };
inline bool enabled() {
    static const bool value = [] { char flag[8]{}; return GetEnvironmentVariableA("SHERYGATE_PROFILE", flag, sizeof(flag)) == 1 && flag[0] == '1'; }();
    return value;
}
struct Stats { std::atomic<unsigned long long> total{0}, peak{0}, calls{0}; };
inline std::array<Stats, Count> stats;
class Scope {
    Stage stage;
    bool measure;
    std::chrono::steady_clock::time_point begin;
public:
    explicit Scope(Stage s): stage(s), measure(enabled()) { if (measure) begin=std::chrono::steady_clock::now(); }
    ~Scope() {
        if (!measure) return;
        const auto ns=static_cast<unsigned long long>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-begin).count());
        auto& v=stats[stage]; v.total.fetch_add(ns,std::memory_order_relaxed); v.calls.fetch_add(1,std::memory_order_relaxed);
        auto peak=v.peak.load(std::memory_order_relaxed);
        while (peak<ns && !v.peak.compare_exchange_weak(peak,ns,std::memory_order_relaxed)) {}
    }
};
inline void flush() {
    if (!enabled()) return;
    static auto previous=std::chrono::steady_clock::now();
    const auto now=std::chrono::steady_clock::now();
    if (now-previous<std::chrono::seconds(5)) return;
    previous=now;
    char directory[MAX_PATH]{};
    const auto length=GetTempPathA(MAX_PATH,directory);
    if (!length || length>=MAX_PATH) return;
    FILE* f=nullptr;
    const auto path=std::string(directory)+"sherygate-performance.log";
    if (fopen_s(&f,path.c_str(),"a") || !f) return;
    constexpr const char* names[]={"aim","visuals","history","animation","extra_scene"};
    fprintf(f,"window_ms=%.0f\n",std::chrono::duration<double,std::milli>(now.time_since_epoch()).count());
    for (int i=0;i<Count;++i) {
        auto& v=stats[i];
        const auto calls=v.calls.exchange(0,std::memory_order_relaxed);
        const double total=v.total.exchange(0,std::memory_order_relaxed)*1e-6;
        const double peak=v.peak.exchange(0,std::memory_order_relaxed)*1e-6;
        fprintf(f,"%s calls=%llu total_ms=%.3f avg_ms=%.3f max_ms=%.3f\n",names[i],calls,total,calls?total/calls:0,peak);
    }
    fclose(f);
}
}
