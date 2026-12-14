#pragma once
#include "overlay.h"
#include "libretro.h"

inline unsigned physicalPort(unsigned port,const Settings& settings) {
    if (settings.device==0) return 4;
    if (settings.device==-1) return port;
    const unsigned first=unsigned(settings.device-1);
    return port==0 ? first : port==first ? 0 : port;
}

struct Pad {
    uint16_t bits=0;
    int16_t axes[2][2]{};
    // Give a staggered Start + Back press time to complete before sending
    // either button to the game. Preserve a short solo tap on release.
    SDL_JoystickID source=-1;
    uint32_t pending=0;
    std::chrono::steady_clock::time_point since{};
    bool delivered=false;
    void poll(unsigned port,const GameInput& input,const Settings& prefs,bool enabled) {
        if (!enabled) { *this={}; return; }
        bits=0;
        const unsigned index=physicalPort(port,prefs);
        const auto instance=index<4 ? input.instances[index] : -1;
        if (source!=instance) { *this={}; source=instance; }
        const auto& setup=prefs.setup(index<4 ? input.profiles[index] : ProfileId{});
        PadState raw{};
        if (index<4) {
            raw=input.pads[index];
            raw.buttons&=~input.blockedButtons[index];
        }
        const uint32_t pair=raw.buttons & 0x30u;
        raw.buttons&=~0x30u;
        auto now=std::chrono::steady_clock::now();
        if (pair!=pending) {
            if (!pair && !delivered) raw.buttons|=pending;
            pending=pair;
            since=now;
            delivered=false;
        }
        if (pair!=0x30u && now-since>=std::chrono::milliseconds(85)) {
            raw.buttons|=pair;
            delivered=true;
        }
        auto down=[&](int action) {
            int k=prefs.keys[action];
            if (!port && k && input.keys[k] && !input.blocked[k]) return true;
            int button=action<14 ? setup.pad[action] : 0;
            return button && (raw.buttons & (1u<<(button-1)));
        };
        auto press=[&](unsigned id,int act) { if (down(act)) bits|=uint16_t(1u<<id); };
        press(RETRO_DEVICE_ID_JOYPAD_B,0);
        press(RETRO_DEVICE_ID_JOYPAD_Y,1);
        press(RETRO_DEVICE_ID_JOYPAD_L2,2);
        press(RETRO_DEVICE_ID_JOYPAD_START,3);
        press(RETRO_DEVICE_ID_JOYPAD_L,4);
        press(RETRO_DEVICE_ID_JOYPAD_R,5);
        press(RETRO_DEVICE_ID_JOYPAD_UP,10);
        press(RETRO_DEVICE_ID_JOYPAD_DOWN,11);
        press(RETRO_DEVICE_ID_JOYPAD_LEFT,12);
        press(RETRO_DEVICE_ID_JOYPAD_RIGHT,13);
        auto axis=[&](int neg,int pos,int16_t fallback) {
            bool left=down(neg), right=down(pos);
            return left || right ? int16_t(32767*(int(right)-int(left))) : fallback;
        };
        axes[0][0]=axis(16,17,raw.x);
        axes[0][1]=axis(14,15,raw.y);
        axes[1][0]=axis(8,9,0);
        axes[1][1]=axis(6,7,0);
    }
};

// Smooth scaling expands pixels before the final linear pass, retaining
// crisp centers. Nearest and bilinear use the original buffer directly.
struct ScaledFrame {
    std::vector<uint32_t> expanded;
    const uint32_t* data;
    int w,h;
    ScaledFrame(const uint32_t* rgb,int width,int height,int filter)
        :data(rgb),w(width),h(height) {
        if (filter!=0 || width>1024 || height>768) return;
        w*=2;
        h*=2;
        expanded.resize(size_t(w)*h);
        for (int y=0;y<height;++y) {
            auto row=expanded.data()+2*w*y;
            for (int x=0;x<width;++x) row[2*x]=row[2*x+1]=rgb[y*width+x];
            std::copy_n(row,w,row+w);
        }
        data=expanded.data();
    }
};
