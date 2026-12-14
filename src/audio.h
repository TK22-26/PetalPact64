#pragma once
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

// SDL owns the output clock on both platforms. The core sends one batch
// per video field, at the cartridge's DAC frequency. Keep a short lead so
// rendering a slow field does not insert silence between successive batches.
class Sound {
    SDL_AudioDeviceID device = 0;
    int hz = 0;
    bool playing = false;
    unsigned starved = 0;
    Uint32 retry = 0;
    unsigned queued() const { return SDL_GetQueuedAudioSize(device)/4; }
    void open(int requested) {
        close();
        hz=requested;
        SDL_AudioSpec desired{};
        desired.freq=hz;
        desired.format=AUDIO_S16SYS;
        desired.channels=2;
        desired.samples=256;
        device=SDL_OpenAudioDevice(nullptr,0,&desired,nullptr,0);
        if (!device) {
            SDL_Log("Audio output unavailable: %s",SDL_GetError());
            retry=SDL_GetTicks()+1000;
        }
    }
public:
    void close() {
        if (device) SDL_CloseAudioDevice(device);
        device=0;
        hz=0;
        playing=false;
    }
    unsigned underruns() const { return starved; }
    size_t submit(const int16_t* samples, size_t count, double rate, int volume) {
        if (!volume || !count) return count;
        int requested=int(std::lround(rate));
        if (hz!=requested || (!device && SDL_TICKS_PASSED(SDL_GetTicks(),retry))) open(requested);
        if (!device) return count;
        if (playing && !queued()) {
            ++starved;
            SDL_PauseAudioDevice(device,1);
            playing=false;
        }
        for (size_t i=0; i<count;) {
            // Wait for the device instead of silently discarding samples
            // when several frames complete together. Bound a stalled device.
            auto start=SDL_GetTicks();
            while (playing && queued()>unsigned(hz)/10) {
                if (SDL_GetTicks()-start>=120) {
                    SDL_Log("Audio output stalled");
                    close();
                    hz=requested;
                    retry=SDL_GetTicks()+1000;
                    return count;
                }
                SDL_Delay(1);
            }
            int16_t pcm[2048];
            const auto n=std::min<size_t>(count-i,1024);
            for (size_t j=0;j<2*n;++j) pcm[j]=int16_t(samples[2*i+j]*volume/100);
            if (SDL_QueueAudio(device,pcm,Uint32(n*4))) {
                SDL_Log("Audio queue stopped: %s",SDL_GetError());
                close();
                hz=requested;
                retry=SDL_GetTicks()+1000;
                return count;
            }
            i+=n;
            // SDL devices open paused. Accumulate about four NTSC fields
            // before starting playback, including on return from settings.
            if (!playing && queued()>=unsigned(hz)*60/1000) {
                SDL_PauseAudioDevice(device,0);
                playing=true;
            }
        }
        return count;
    }

    // Let small clock differences correct themselves gradually. Only the
    // frame deadline changes. The sample rate and pitch stay fixed.
    double frameTime(double fps) const {
        if (!playing) return 1.0/fps;
        const double lead=double(queued())/hz;
        const double correction=std::clamp((lead-.065)*.2,-.006,.006);
        return (1.0+correction)/fps;
    }
};
