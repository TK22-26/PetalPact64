// Controller family profiles adapted from Caper64. See LICENSE.
#pragma once
#include <array>
#include <cstdint>
#include <string>

enum class PadFamily : uint8_t {
    none, xbox, dualshock, dualsense, switch_pro, steam_deck, receiver, generic, count
};

// Four live pads of the same family can have distinct settings. Keep the
// first occurrence stable across USB/Bluetooth and player slot changes.
struct ProfileId {
    PadFamily family = PadFamily::none;
    unsigned copy = 0;
    bool operator==(const ProfileId&) const = default;
    static constexpr unsigned count = (unsigned(PadFamily::count)-1)*4;
    unsigned index() const { return (unsigned(family)-1)*4+copy; }
    static ProfileId at(unsigned i) { return {PadFamily(1+i/4),i%4}; }
    std::string name(bool key=false) const {
        static constexpr const char* labels[]{"Gamepad","Xbox","DualShock","DualSense",
                                               "Switch Pro","Steam Deck","8BitDo RX","Generic"};
        static constexpr const char* keys[]{"","xbox","dualshock","dualsense",
                                             "switch_pro","steam_deck","8bitdo_rx","generic"};
        std::string result = (key ? keys : labels)[unsigned(family)];
        if (copy) result += (key ? "_" : " ") + std::to_string(copy+1);
        return result;
    }
};

struct PadSetup {
    bool operator==(const PadSetup&) const = default;
    std::array<int,14> pad{13,14,17,5,9,10,19,20,21,22,1,2,3,4};
    int deadzone = 13;
    bool reverse_ab = false;

    // Normalize once, before navigation, rebinding and gameplay diverge.
    uint32_t buttons(uint32_t raw) const {
        constexpr uint32_t a = 1u<<12, b = 1u<<13;
        if (!reverse_ab) return raw;
        return (raw & ~(a|b)) | ((raw & a)<<1) | ((raw & b)>>1);
    }
};
