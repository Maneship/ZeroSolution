#pragma once
#include <Windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>
#pragma comment(lib,"winmm.lib")

namespace scuni_esp {
enum class MenuSound { Hover,Click,On,Off,Open,Close };
class MenuAudio {
    std::array<std::vector<char>,6> clips;
    std::mutex mutex;
    std::condition_variable wake;
    std::deque<MenuSound> queue;
    bool stopping{};
    std::atomic_uint failures{};
    std::thread worker;
    static std::vector<char> synth(unsigned index) {
        constexpr unsigned rate=44100;
        const std::array<double,6> length{.022,.036,.065,.055,.105,.085};
        const std::array<double,6> frequency{1350,820,1050,700,520,900};
        const unsigned count=static_cast<unsigned>(rate*length[index]);
        std::vector<char> wav(44+count*2);
        const auto put=[&](int at,std::uint32_t value,int bytes){for(int i=0;i<bytes;++i)wav[at+i]=static_cast<char>(value>>(i*8));};
        std::memcpy(wav.data(),"RIFF",4);put(4,36+count*2,4);std::memcpy(wav.data()+8,"WAVEfmt ",8);
        put(16,16,4);put(20,1,2);put(22,1,2);put(24,rate,4);put(28,rate*2,4);put(32,2,2);put(34,16,2);
        std::memcpy(wav.data()+36,"data",4);put(40,count*2,4);
        double phase=0;
        for(unsigned i=0;i<count;++i) {
            const double t=static_cast<double>(i)/rate,progress=static_cast<double>(i)/count;
            const double sweep=index==4?1+progress*1.2:(index==5?1-progress*.55:1-progress*.12);
            phase+=6.28318530718*frequency[index]*sweep/rate;
            const double envelope=(std::min)(1.0,t/.003)*std::pow(1-progress,2);
            const double amplitude=(index==0?.035:.09)*.70*envelope;
            const auto sample=static_cast<std::int16_t>(32767*amplitude*(std::sin(phase)+.18*std::sin(phase*2.01)));
            put(44+i*2,static_cast<std::uint16_t>(sample),2);
        }
        return wav;
    }
public:
    MenuAudio() {
        for(unsigned i=0;i<clips.size();++i)clips[i]=synth(i);
        worker=std::thread([this]{
            for(;;) {
                MenuSound sound;
                {std::unique_lock lock(mutex);wake.wait(lock,[&]{return stopping||!queue.empty();});
                 if(stopping)return;sound=queue.front();queue.pop_front();}
                if(!PlaySoundA(clips[static_cast<unsigned>(sound)].data(),nullptr,SND_MEMORY|SND_SYNC|SND_NODEFAULT))
                    failures.fetch_add(1,std::memory_order_relaxed);
            }
        });
    }
    ~MenuAudio() {
        {std::lock_guard lock(mutex);stopping=true;queue.clear();}wake.notify_one();
        if(worker.joinable())worker.join();
    }
    void play(MenuSound sound) {
        {std::lock_guard lock(mutex);
         if(stopping)return;
         if(sound==MenuSound::Hover&&!queue.empty())return;
         if(queue.size()>=3)queue.pop_front();queue.push_back(sound);}
        wake.notify_one();
    }
    unsigned playbackFailures() const noexcept {return failures.load(std::memory_order_relaxed);}
};


}
