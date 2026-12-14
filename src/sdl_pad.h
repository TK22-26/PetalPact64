#pragma once
#include <SDL.h>
#include "pad_profiles.h"
#include <string_view>

inline PadFamily controllerFamily(SDL_GameControllerType type, unsigned vendor,
                                  unsigned product, std::string_view name) {
    auto mentions=[&](const char* label){ return name.find(label)!=std::string_view::npos; };
    if (mentions("Steam Deck")) return PadFamily::steam_deck;
    if (type==SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO || (vendor==0x057e && product==0x2009))
        return PadFamily::switch_pro;
    if (vendor==0x2dc8 && product==0x3106) return PadFamily::receiver;
    switch (type) {
        case SDL_CONTROLLER_TYPE_XBOX360:
        case SDL_CONTROLLER_TYPE_XBOXONE: return PadFamily::xbox;
        case SDL_CONTROLLER_TYPE_PS3:
        case SDL_CONTROLLER_TYPE_PS4: return PadFamily::dualshock;
        case SDL_CONTROLLER_TYPE_PS5: return PadFamily::dualsense;
        default: break;
    }
    if (mentions("DualSense")) return PadFamily::dualsense;
    if (mentions("DualShock") || mentions("DUALSHOCK")) return PadFamily::dualshock;
    if (mentions("Switch Pro") || mentions("Nintendo Switch")) return PadFamily::switch_pro;
    if (mentions("Xbox") || mentions("XBOX")) return PadFamily::xbox;
    return PadFamily::generic;
}
#include <array>
#include <cstdint>

// Physical button IDs are one-based. 1..16 follow the desktop controller
// layout, 17..18 are the triggers, 19..22 are right stick up/down/left/right.
// Axes are SDL coordinates, with negative Y pointing up.
struct PadState {
    uint32_t buttons = 0;
    int16_t x = 0, y = 0, rx = 0, ry = 0;
    bool chord = false;
};

// One owner per host. The host combines keyboard input with port zero
// after reading the pad, and decides when its own window has focus.
class SdlPads {
    struct Slot {
        SDL_GameController* controller = nullptr;
        SDL_Joystick* stick = nullptr;
        SDL_JoystickID id = -1;
        ProfileId profile{};
        PadState sample{};
        bool chordLatched = false;

        void clear() {
            // A GameController owns its underlying joystick.
            if (controller) SDL_GameControllerClose(controller);
            else if (stick) SDL_JoystickClose(stick);
            *this = {};
        }
    };
    std::array<Slot, 4> slots{};
    int lastCount = -1;
    Uint32 retry = 0;
    bool started = false;

    bool known(SDL_JoystickID id) const {
        for (const auto& slot : slots) if (slot.id == id) return true;
        return false;
    }

    void discover(int count) {
        for (int i = 0; i < count; ++i) {
            auto free = slots.begin();
            while (free != slots.end() && free->stick) ++free;
            if (free == slots.end()) return;
            const auto id = SDL_JoystickGetDeviceInstanceID(i);
            if (id < 0 || known(id)) continue;
            if (SDL_IsGameController(i)) free->controller = SDL_GameControllerOpen(i);
            free->stick = free->controller ? SDL_GameControllerGetJoystick(free->controller)
                                           : SDL_JoystickOpen(i);
            if (!free->stick) {
                free->clear();
                continue;
            }
            free->id = id;
            auto type = free->controller ? SDL_GameControllerGetType(free->controller)
                                         : SDL_CONTROLLER_TYPE_UNKNOWN;
            const char* name = free->controller ? SDL_GameControllerName(free->controller)
                                                : SDL_JoystickName(free->stick);
            free->profile.family = controllerFamily(type,SDL_JoystickGetVendor(free->stick),
                                                    SDL_JoystickGetProduct(free->stick),name ? name : "");
            for (unsigned copy=0; copy<slots.size(); ++copy) {
                free->profile.copy = copy;
                bool used = false;
                for (const auto& other : slots)
                    if (&other != &*free && other.profile==free->profile) used = true;
                if (!used) break;
            }
        }
    }

    static constexpr uint32_t bit(unsigned index) { return 1u << (index - 1); }

    static PadState poll(const Slot& slot) {
        PadState out{};
        auto press = [&](unsigned index, bool down) {
            if (down) out.buttons |= bit(index);
        };
        bool digitalOnly;
        if (auto* pad = slot.controller) {
            static constexpr SDL_GameControllerButton buttons[] = {
                SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN,
                SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
                SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK,
                SDL_CONTROLLER_BUTTON_LEFTSTICK, SDL_CONTROLLER_BUTTON_RIGHTSTICK,
                SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
                SDL_CONTROLLER_BUTTON_INVALID, SDL_CONTROLLER_BUTTON_INVALID,
                SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B,
                SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y
            };
            for (unsigned i = 0; i < 16; ++i)
                if (buttons[i] != SDL_CONTROLLER_BUTTON_INVALID)
                    press(i + 1, SDL_GameControllerGetButton(pad, buttons[i]) != 0);
            auto axis = [pad](SDL_GameControllerAxis a) { return SDL_GameControllerGetAxis(pad, a); };
            out.x = axis(SDL_CONTROLLER_AXIS_LEFTX);
            out.y = axis(SDL_CONTROLLER_AXIS_LEFTY);
            out.rx = axis(SDL_CONTROLLER_AXIS_RIGHTX);
            out.ry = axis(SDL_CONTROLLER_AXIS_RIGHTY);
            press(17, axis(SDL_CONTROLLER_AXIS_TRIGGERLEFT) >= 65 * 128);
            press(18, axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT) >= 65 * 128);
            digitalOnly = SDL_GameControllerGetBindForAxis(pad, SDL_CONTROLLER_AXIS_LEFTX).bindType
                           == SDL_CONTROLLER_BINDTYPE_NONE;
        } else {
            auto* joy = slot.stick;
            const int n = SDL_JoystickNumButtons(joy);
            const int a = SDL_JoystickNumAxes(joy);
            auto button = [joy, n](int b) { return b >= 0 && b < n && SDL_JoystickGetButton(joy, b); };
            if (a >= 2) {
                out.x = SDL_JoystickGetAxis(joy, 0);
                out.y = SDL_JoystickGetAxis(joy, 1);
            }
            if (a >= 4) {
                out.rx = SDL_JoystickGetAxis(joy, 2);
                out.ry = SDL_JoystickGetAxis(joy, 3);
            }
            digitalOnly = a < 2;
            if (SDL_JoystickNumHats(joy) > 0) {
                const auto hat = SDL_JoystickGetHat(joy, 0);
                press(1, (hat & SDL_HAT_UP) != 0);
                press(2, (hat & SDL_HAT_DOWN) != 0);
                press(3, (hat & SDL_HAT_LEFT) != 0);
                press(4, (hat & SDL_HAT_RIGHT) != 0);
                press(8, button(11));
            } else {
                for (int i = 0; i < 4; ++i) press(unsigned(i + 1), button(11 + i));
            }
            // Zero-based Start/Back: 9/8 (10+ buttons), 7/8 (9), 7/2 (8),
            // 3/2 (7). Smaller pads have no spare Back button after A/B,
            // Z, Start and shoulders. SDL_GAMECONTROLLERCONFIG can override
            // this whole fallback with a device-specific controller mapping.
            press(5, button(n >= 10 ? 9 : n >= 8 ? 7 : 3));
            press(6, button(n >= 9 ? 8 : n >= 7 ? 2 : -1));
            press(7, button(10));
            press(9, button(4));
            press(10, button(5));
            press(13, button(0));
            press(14, button(1));
            press(15, n >= 9 && button(2));
            press(16, n >= 8 && button(3));
            press(17, button(n >= 7 ? 6 : 2));
            press(18, n >= 10 && button(7));
        }
        if (digitalOnly) {
            auto held = [&](unsigned index) { return int((out.buttons & bit(index)) != 0); };
            out.x = int16_t(32767 * (held(4) - held(3)));
            out.y = int16_t(32767 * (held(2) - held(1)));
        }
        press(19, out.ry < -16384);
        press(20, out.ry > 16384);
        press(21, out.rx < -16384);
        press(22, out.rx > 16384);
        return out;
    }

public:
    SdlPads() = default;
    SdlPads(const SdlPads&) = delete;
    SdlPads& operator=(const SdlPads&) = delete;
    ~SdlPads() { close(); }

    bool open() {
        if (started) return true;
#ifdef SDL_HINT_JOYSTICK_HIDAPI_SWITCH
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI_SWITCH, "1");
#endif
#ifdef SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS
        SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "1");
#endif
#ifdef _WIN32
        // This native window isn't managed by SDL. The host gates input.
        SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
#endif
        if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) return false;
        started = true;
#ifdef _WIN32
        // Native Win32 pumps its own message queue. Avoid queuing unused
        // SDL input events when polling controllers directly.
        SDL_GameControllerEventState(SDL_DISABLE);
        SDL_JoystickEventState(SDL_DISABLE);
#endif
        update();
        return true;
    }

    void close() {
        if (!started) return;
        for (auto& slot : slots) slot.clear();
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
        started = false;
        lastCount = -1;
    }

    void update() {
        if (!started) return;
        SDL_GameControllerUpdate();
        // Device indices change on unplug. Keep connected instance IDs
        // in their original ports, and fill holes with new devices.
        SDL_LockJoysticks();
        for (auto& slot : slots) {
            if (slot.stick && !SDL_JoystickGetAttached(slot.stick)) {
                slot.clear();
                lastCount = -1;
            }
        }
        const int count = SDL_NumJoysticks();
        const auto now = SDL_GetTicks();
        if (lastCount != count || SDL_TICKS_PASSED(now, retry)) {
            lastCount = count;
            retry = now + 500;
            discover(count);
        }
        // Sample once per update. The host can read a slot multiple times
        // without consuming the chord, merging pads or filtering Start.
        constexpr auto combo = bit(5) | bit(6);
        for (auto& slot : slots) {
            if (!slot.stick) continue;
            slot.sample = poll(slot);
            const auto held = slot.sample.buttons & combo;
            slot.sample.chord = held == combo && !slot.chordLatched;
            if (held == combo) slot.chordLatched = true;
            else if (!held) slot.chordLatched = false;
        }
        SDL_UnlockJoysticks();
    }

    ProfileId profile(unsigned port) const {
        return connected(port) ? slots[port].profile : ProfileId{};
    }
    SDL_JoystickID instance(unsigned port) const {
        return connected(port) ? slots[port].id : -1;
    }
    bool connected(unsigned port) const {
        return port < slots.size() && slots[port].stick;
    }

    PadState state(unsigned port, int deadzone) const {
        if (!connected(port)) return {};
        auto out = slots[port].sample;
        // Percent radial cutoff. Preserve full travel outside the deadzone.
        const int radius = (deadzone < 0 ? 0 : deadzone > 100 ? 100 : deadzone) * 32768 / 100;
        auto filter = [radius](int16_t& x, int16_t& y) {
            if (int64_t(x)*x + int64_t(y)*y <= int64_t(radius)*radius) x = y = 0;
            if (x == -32768) x = -32767;
            if (y == -32768) y = -32767;
        };
        filter(out.x, out.y);
        filter(out.rx, out.ry);
        return out;
    }
};
