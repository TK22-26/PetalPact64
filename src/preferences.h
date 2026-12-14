#pragma once
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cstdlib>
#include <unistd.h>
#endif
#include "pad_profiles.h"
#include <optional>
#include <array>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

struct Settings : PadSetup {
    bool operator==(const Settings&) const = default;
    int resolution = 1, filtering = 2, volume = 100, device = -1;
    bool fullscreen = false, muted = false, pause_inactive = false, englishText = true;
    // A, B, Z, Start, L, R, C, D-pad, stick. Each group uses up/down/left/right.
    std::array<int, 18> keys{'J','K',32,13,'Q','E',38,40,37,39,'I','M','U','O','W','S','A','D'};
    std::array<std::optional<PadSetup>,ProfileId::count> profiles{};

    PadSetup& setup(ProfileId id) {
        if (id.family == PadFamily::none) return *this;
        auto& profile = profiles[id.index()];
        if (!profile) {
            // Only the first device inherits legacy global bindings.
            bool first = true;
            for (const auto& saved : profiles) if (saved) { first=false; break; }
            profile = first ? static_cast<const PadSetup&>(*this) : PadSetup{};
            // The 3106 receiver exposes positional input even for a Switch
            // pad. Respect an existing manual A/B swap on migrated setups.
            if (id.family == PadFamily::receiver && profile->pad[0]==13 && profile->pad[1]==14)
                profile->reverse_ab = true;
        }
        return *profile;
    }
    const PadSetup& setup(ProfileId id) const {
        if (id.family != PadFamily::none && profiles[id.index()]) return *profiles[id.index()];
        return *this;
    }
};

namespace preferences_detail {
namespace fs = std::filesystem;
using Json = nlohmann::json;
inline constexpr size_t maxBytes = 1024 * 1024;

inline void validate(const Settings& s) {
    if ((s.resolution != 0 && s.resolution != 1 && s.resolution != 2 && s.resolution != 4) ||
        s.filtering < 0 || s.filtering > 2 || s.volume < 0 || s.volume > 100 ||
        s.device < -1 || s.device > 4)
        throw std::runtime_error("Unsupported settings value");
    for (int k : s.keys)
        if (k < 0 || k > 255 || k == 27 || k == 113 || k == 122)
            throw std::runtime_error("Invalid or reserved keyboard binding");
    auto check = [](const PadSetup& pad) {
        if (pad.deadzone < 5 || pad.deadzone > 40)
            throw std::runtime_error("Invalid controller dead zone");
        for (int p : pad.pad)
            if (p < 0 || p > 22 || p == 11 || p == 12)
                throw std::runtime_error("Invalid gamepad binding");
    };
    check(s);
    for (const auto& profile : s.profiles) if (profile) check(*profile);
}

inline Json read(const fs::path& path) {
    if (!fs::exists(path)) return Json::object();
    if (!fs::is_regular_file(path)) throw std::runtime_error("Invalid settings path");
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    const std::streamoff length = file.tellg();
    if (length <= 0 || length > std::streamoff(maxBytes))
        throw std::runtime_error("Unreadable, empty or oversized settings file");
    std::string data(size_t(length), '\0');
    if (!file.seekg(0).read(data.data(), length) || file.peek() != EOF || file.bad() ||
        data.find('\0') != std::string::npos)
        throw std::runtime_error("Could not read settings");
    // Refuse ambiguous documents before merging. A normal JSON parse would
    // silently discard the first occurrence of a repeated launcher field.
    std::vector<std::set<std::string>> objects;
    auto check = [&](int depth, Json::parse_event_t event, Json& value) {
        using Event = Json::parse_event_t;
        if (depth > 64) throw std::runtime_error("Settings nested too deeply");
        if (event == Event::object_start) objects.emplace_back();
        if (event == Event::object_end) objects.pop_back();
        if (event == Event::key && !objects.back().insert(value.get<std::string>()).second)
            throw std::runtime_error("Duplicate settings field");
        return true;
    };
    try {
        Json result = Json::parse(data, check);
        if (!result.is_object()) throw std::runtime_error("Settings must be a JSON object");
        return result;
    } catch (const Json::exception&) {
        throw std::runtime_error("Invalid JSON in settings file");
    }
}

// The launcher can supply quoted scalars. Parse the entire value, including
// the sign, without narrowing large unsigned JSON numbers into valid codes.
inline int number(const Json& v) {
    const auto text = v.is_string() ? v.get<std::string>() : v.dump();
    int n = 0;
    const auto end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, n);
    if (result.ec != std::errc{} || result.ptr != end)
        throw std::runtime_error("Invalid integer in settings");
    return n;
}

inline Settings decode(const Json& j, bool hasEnglish, bool initialEnglish=true) {
    Settings s;
    s.englishText=hasEnglish && initialEnglish;
    auto integer = [&](const char* name, int& value) {
        if (j.contains(name)) value = number(j.at(name));
    };
    auto flag = [&](const char* name, bool& value) {
        if (!j.contains(name)) return;
        const auto& v = j.at(name);
        if (v == true || v == "true" || v == "1" || (v.is_number_integer() && v == 1)) value = true;
        else if (v == false || v == "false" || v == "0" || (v.is_number_integer() && v == 0)) value = false;
        else throw std::runtime_error("Invalid boolean in settings");
    };
    auto bindings = [&](const Json& obj, const char* name, auto& values) {
        if (!obj.contains(name)) return;
        const auto& a = obj.at(name);
        if (!a.is_array() || a.size() != values.size())
            throw std::runtime_error("Invalid binding count");
        for (size_t i = 0; i < values.size(); ++i) values[i] = number(a[i]);
    };
    integer("resolution", s.resolution);
    integer("filtering", s.filtering);
    integer("volume", s.volume);
    integer("device", s.device);
    integer("deadzone", s.deadzone);
    flag("fullscreen", s.fullscreen);
    flag("muted", s.muted);
    flag("pause_inactive", s.pause_inactive);
    if (hasEnglish) flag("english", s.englishText);
    bindings(j,"keys",s.keys);
    bindings(j,"pad",s.pad);
    flag("reverse_ab",s.reverse_ab);
    if (j.contains("controller_profiles")) {
        const auto& bank = j.at("controller_profiles");
        if (!bank.is_object()) throw std::runtime_error("Invalid controller profiles");
        for (unsigned i=0; i<s.profiles.size(); ++i) {
            auto key = ProfileId::at(i).name(true);
            if (!bank.contains(key)) continue;
            const auto& obj = bank.at(key);
            if (!obj.is_object() || !obj.contains("pad") || !obj.contains("deadzone") ||
                !obj.contains("reverse_ab") || !obj.at("reverse_ab").is_boolean())
                throw std::runtime_error("Invalid controller profile");
            auto& p = s.profiles[i].emplace();
            bindings(obj,"pad",p.pad);
            p.deadzone = number(obj.at("deadzone"));
            p.reverse_ab = obj.at("reverse_ab").get<bool>();
        }
    }
    validate(s);
    return s;
}

inline void replace(const fs::path& path, const std::string& data) {
    if (data.size() > maxBytes) throw std::runtime_error("Settings too large to save");
    if (path.has_parent_path()) fs::create_directories(path.parent_path());
#ifdef _WIN32
    const auto tmp = path.wstring() + L"." + std::to_wstring(GetCurrentProcessId()) +
                     L"." + std::to_wstring(GetTickCount64()) + L".tmp";
    HANDLE file = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) throw std::runtime_error("Cannot create temporary settings file");
    DWORD count = 0;
    bool ok = WriteFile(file, data.data(), DWORD(data.size()), &count, nullptr) &&
              count == data.size() && FlushFileBuffers(file);
    ok = CloseHandle(file) && ok;
    if (ok && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        return;
    DeleteFileW(tmp.c_str());
#else
    auto tmp = path.string() + ".XXXXXX";
    int fd = mkstemp(tmp.data());
    if (fd < 0) throw std::runtime_error("Cannot create temporary settings file");
    bool ok = ::write(fd, data.data(), data.size()) == ssize_t(data.size()) && ::fsync(fd) == 0;
    ok = ::close(fd) == 0 && ok;
    if (ok && ::rename(tmp.c_str(), path.c_str()) == 0) return;
    ::unlink(tmp.c_str());
#endif
    throw std::runtime_error("Cannot replace settings file");
}
} // namespace preferences_detail

inline void loadSettings(const std::filesystem::path& path, Settings& s, bool hasEnglish) {
    s = preferences_detail::decode(preferences_detail::read(path), hasEnglish, s.englishText);
}

inline void saveSettings(const std::filesystem::path& path, const Settings& s, bool hasEnglish) {
    using namespace preferences_detail;
    validate(s);
    auto j = read(path);
    decode(j, hasEnglish); // Leave invalid files intact, including changes since launch.
    if (!j.contains("schema")) j["schema"] = 1;
    auto integer = [&](const char* name, int value) {
        auto& old = j[name];
        if (old.is_string()) old = std::to_string(value);
        else old = value;
    };
    auto flag = [&](const char* name, bool value) {
        auto& old = j[name];
        if (old.is_number_integer() || old == "0" || old == "1") integer(name, value ? 1 : 0);
        else if (old.is_string()) old = value ? "true" : "false";
        else old = value;
    };
    integer("resolution", s.resolution);
    integer("filtering", s.filtering);
    integer("volume", s.volume);
    integer("device", s.device);
    integer("deadzone", s.deadzone);
    flag("fullscreen", s.fullscreen);
    flag("muted", s.muted);
    flag("pause_inactive", s.pause_inactive);
    if (hasEnglish) flag("english", s.englishText);
    j["keys"] = s.keys;
    j["pad"] = s.pad;
    flag("reverse_ab",s.reverse_ab);
    for (unsigned i=0; i<s.profiles.size(); ++i) {
        if (!s.profiles[i]) continue;
        auto& obj = j["controller_profiles"][ProfileId::at(i).name(true)];
        const auto& p = *s.profiles[i];
        obj["pad"] = p.pad;
        obj["deadzone"] = p.deadzone;
        obj["reverse_ab"] = p.reverse_ab;
    }
    replace(path, j.dump(2) + "\n");
}
