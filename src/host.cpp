// Win64 desktop host for a compiled NHFJ program and its hardware runtime.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#define RETRO_API
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <bcrypt.h>
#define SDL_MAIN_HANDLED
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "input.h"
#include "audio.h"
#include "game.h"
#include "storage.h"
#ifdef ENGLISH_TEXT
#include "english/language.h"
#endif

namespace fs = std::filesystem;
using namespace std::chrono;
using bytes = std::vector<uint8_t>;

namespace {
fs::path romPath, destination, restartRom;
bool portable=false, restartPortable=false;
Settings settings;
GameInput controls;
Overlay overlay;
bool forceMute=false;
int overrideVolume=-1;
int outputVolume() { return overrideVolume>=0 ? overrideVolume : settings.volume; }
fs::path profile;
std::string saveDir, systemDir;
FILE *logfile = nullptr;
bool stopped = false;
HWND window = nullptr;
double fps = 60.0, rate = 32040.0;

void report(const char *format, ...) {
    for (FILE *file : std::array<FILE *,2>{stdout, logfile}) {
        if (!file) continue;
        va_list ap;
        va_start(ap, format);
        vfprintf(file, format, ap);
        va_end(ap);
        fputc('\n', file);
        fflush(file);
    }
}

void coreLog(retro_log_level level, const char *format, ...) {
    if (level < RETRO_LOG_WARN) return;
    char line[1024];
    va_list ap;
    va_start(ap, format);
    vsnprintf(line, sizeof line, format, ap);
    va_end(ap);
    report("hardware: %s", line);
}

std::wstring environment(const wchar_t *name) {
    const wchar_t *value = _wgetenv(name);
    return value ? value : L"";
}
std::string utf8(const fs::path &path) {
    auto data = path.u8string();
    return std::string(data.begin(), data.end());
}

void parseOptions(int count, wchar_t **args) {
    for (int i=1; i<count; ++i) {
        std::wstring arg=args[i];
        if (arg == L"--portable") { portable=true; continue; }
        if (arg == L"--play") continue;
        if (!romPath.empty()) throw std::runtime_error("Choose one cartridge to play");
        if (arg == L"--rom" && i+1<count) romPath=args[++i];
        else if (arg.starts_with(L"--rom=")) romPath=arg.substr(6);
        else if (!arg.empty() && arg[0]!=L'-') romPath=arg;
        else throw std::runtime_error("Use --play --rom followed by your cartridge path");
        if (romPath.empty()) throw std::runtime_error("Missing cartridge path");
    }
}

bool chooseROM() {
    wchar_t file[32768]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof dialog;
    dialog.lpstrTitle = L"Choose a cartridge for " GAME_NAME;
    dialog.lpstrFile = file;
    dialog.nMaxFile = ARRAYSIZE(file);
    dialog.lpstrFilter = L"Nintendo 64 cartridges (*.z64, *.v64, *.n64)\0*.z64;*.v64;*.n64\0";
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&dialog)) return false;
    romPath = file;
    return true;
}

bytes readFile(const fs::path &path, size_t limit) {
    std::ifstream stream(path, std::ios::binary | std::ios::ate);
    if (!stream || stream.tellg() < 0 || uint64_t(stream.tellg()) > limit)
        throw std::runtime_error("Cannot read file or file is too large");
    bytes data(size_t(stream.tellg()), 0);
    stream.seekg(0);
    if (!stream.read(reinterpret_cast<char *>(data.data()), data.size()))
        throw std::runtime_error("Incomplete file");
    return data;
}

bytes readCartridge(const fs::path& path,const std::string& expected={}) {
    auto data = readFile(path, 64u << 20);
    if (data.size() < 4096 || data.size() % 4)
        throw std::runtime_error("Incomplete Nintendo 64 cartridge");
    if (!memcmp(data.data(), "\x37\x80\x40\x12", 4)) {
        for (size_t i = 0; i < data.size(); i += 2) std::swap(data[i], data[i+1]);
    } else if (!memcmp(data.data(), "\x40\x12\x37\x80", 4)) {
        for (size_t i = 0; i < data.size(); i += 4) {
            std::swap(data[i], data[i+3]);
            std::swap(data[i+1], data[i+2]);
        }
    }
    if (memcmp(data.data(), "\x80\x37\x12\x40", 4))
        throw std::runtime_error("Unrecognized cartridge format. Extract the ROM before opening it.");
    BCRYPT_ALG_HANDLE alg{};
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0)
        throw std::runtime_error("Windows SHA-256 unavailable");
    uint8_t hash[32];
    auto status = BCryptHash(alg, nullptr, 0, data.data(), ULONG(data.size()), hash, sizeof hash);
    BCryptCloseAlgorithmProvider(alg, 0);
    if (status != 0) throw std::runtime_error("Could not verify cartridge");
    char digest[65]{};
    for (int i = 0; i < 32; ++i) sprintf(digest+2*i, "%02x", hash[i]);
    if (!expected.empty()) {
        if (digest!=expected) throw std::runtime_error("A cartridge does not match its edition");
        return data;
    }
    if (_stricmp(digest, GAME_SHA256))
        throw std::runtime_error("Wrong cartridge or unsupported revision. See the supported ROM in the README.");
    return data;
}

std::vector<storage::Edition> editions() {
    return {{utf8(GAME_CART_ID),GAME_SHA256}};
}

void locateProfile() {
    fs::path fallback;
    auto assigned=environment(L"RECOMPLAUNCHER_DATA");
    auto local=environment(L"LOCALAPPDATA");
    if (!local.empty()) fallback=fs::path(local)/GAME_ID;
    profile=storage::resolve(assigned,portable,fallback);
    menu::detail::info.managed=!assigned.empty();
    menu::detail::info.folder=storage::display(profile);
    if (romPath.empty()) romPath=storage::imported(profile,editions());
}

void openProfile() {
    storage::prepare(profile);
    saveDir = utf8(profile/L"saves");
    systemDir = utf8(profile/L"system");

    auto& info=menu::detail::info;
    info.name=utf8(GAME_ID);
    info.title=utf8(GAME_NAME);
    info.cartridge=utf8(GAME_CART_ID);
#ifdef ENGLISH_TEXT
    info.englishText=true;
#endif
    settings.englishText=info.englishText;
    try {
        loadSettings(profile/"settings.json", settings, info.englishText);
    } catch (const std::exception& error) {
        info.saveFailed=true;
        report("Cannot load settings: %s",error.what());
    }
    auto audioConfig = environment(L"JFG_MASTER_VOLUME_CONFIG");
    if (!audioConfig.empty()) {
        std::ifstream file{fs::path(audioConfig)};
        if (!file) throw std::runtime_error("Cannot open private audio config");
        std::string line;
        while (getline(file, line)) {
            if (line == "muted=1") forceMute = true;
            if (line.starts_with("volume=")) overrideVolume = std::clamp(std::stoi(line.substr(7)),0,100);
        }
    }
}

#ifdef ENGLISH_TEXT
std::wstring gameTitle() {
    std::wstring name=GAME_ID L"   |   " GAME_NAME;
    return name+(settings.englishText ? L"   [F2: Japanese]" : L"   [F2: English]");
}
#endif

struct Video {
    std::array<uint32_t, 2048*1536> rgb{};
    unsigned width = 0, height = 0;
    bool unsupported = false;

    BITMAPINFO info() const {
        BITMAPINFO b{};
        auto &h = b.bmiHeader;
        h.biSize = sizeof h;
        h.biWidth = LONG(width);
        h.biHeight = -LONG(height);
        h.biPlanes = 1;
        h.biBitCount = 32;
        h.biSizeImage = width*height*4;
        return b;
    }
    void refresh(const void *pixels, unsigned w, unsigned h, size_t pitch) {
        if (!pixels) return;
        if (pixels == RETRO_HW_FRAME_BUFFER_VALID || w > 2048 || h > 1536 || !w || !h || pitch < w*4) {
            unsupported = true;
            return;
        }
        width = w;
        height = h;
        for (unsigned y=0; y<h; ++y)
            memcpy(rgb.data()+y*w, static_cast<const uint8_t *>(pixels)+y*pitch, w*4);
    }
    void present(HDC dc) const {
        RECT r{};
        GetClientRect(window,&r);
        if (overlay.open && overlay.surface) {
            auto* menu=overlay.surface;
            auto b=info();
            b.bmiHeader.biWidth=menu->w;
            b.bmiHeader.biHeight=-menu->h;
            b.bmiHeader.biSizeImage=menu->pitch*menu->h;
            SetStretchBltMode(dc,HALFTONE);
            SetBrushOrgEx(dc,0,0,nullptr);
            StretchDIBits(dc,0,0,r.right,r.bottom,0,0,menu->w,menu->h,menu->pixels,&b,DIB_RGB_COLORS,SRCCOPY);
            return;
        }
        int w=std::min(r.right, r.bottom*4/3), h=w*3/4;
        int x=(r.right-w)/2, y=(r.bottom-h)/2;
        if (x || y || !width) {
            RECT margins[]={{0,0,x,r.bottom},{x+w,0,r.right,r.bottom},{x,0,x+w,y},{x,y+h,x+w,r.bottom}};
            if (!width) FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
            else for (const auto &rect:margins) FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        }
        if (!width || !h) return;
        auto b=info();
        ScaledFrame frame(rgb.data(),width,height,settings.filtering);
        b.bmiHeader.biWidth=frame.w;
        b.bmiHeader.biHeight=-frame.h;
        b.bmiHeader.biSizeImage=frame.w*frame.h*4;
        SetStretchBltMode(dc,settings.filtering==2 ? COLORONCOLOR : HALFTONE);
        if (settings.filtering!=2) SetBrushOrgEx(dc,0,0,nullptr);
        StretchDIBits(dc,x,y,w,h,0,0,frame.w,frame.h,frame.data,&b,DIB_RGB_COLORS,SRCCOPY);
    }
} video;

void toggleFullscreen() {
    static WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT)};
    auto style=GetWindowLongW(window,GWL_STYLE);
    if (style & WS_OVERLAPPEDWINDOW) {
        MONITORINFO monitor{sizeof(MONITORINFO)};
        if (!GetWindowPlacement(window,&placement) ||
            !GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTOPRIMARY),&monitor)) return;
        auto &r=monitor.rcMonitor;
        SetWindowLongW(window,GWL_STYLE,style & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(window,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
    } else {
        SetWindowLongW(window,GWL_STYLE,style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(window,&placement);
        SetWindowPos(window,nullptr,0,0,0,0,SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
    }
}
LRESULT CALLBACK onMessage(HWND hwnd, UINT msg, WPARAM key, LPARAM param) {
    switch(msg) {
    case WM_KEYDOWN: case WM_KEYUP:
        if (msg==WM_KEYUP || !(param & (1ULL<<30))) controls.key(int(key),msg==WM_KEYDOWN);
        return 0;
    case WM_SYSKEYDOWN: case WM_SYSKEYUP:
        if (key==VK_MENU) controls.key(int(key),msg==WM_SYSKEYDOWN);
        break;
    case WM_KILLFOCUS: controls.unfocus(); return 0;
    case WM_MOUSEMOVE: case WM_LBUTTONDOWN: case WM_LBUTTONUP: {
        RECT rect{};
        GetClientRect(hwnd,&rect);
        controls.point(short(LOWORD(param)),short(HIWORD(param)),rect.right,rect.bottom);
        if (msg==WM_LBUTTONDOWN) {
            SetCapture(hwnd);
            controls.mouseDown=controls.click=true;
        }
        if (msg==WM_LBUTTONUP) {
            controls.mouseDown=false;
            ReleaseCapture();
        }
        return 0;
    }
    case WM_CAPTURECHANGED: controls.mouseDown=false; return 0;
    case WM_MOUSEWHEEL:
        controls.wheel+=float(GET_WHEEL_DELTA_WPARAM(key))/WHEEL_DELTA;
        return 0;
    case WM_CLOSE: stopped=true; return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(hwnd,&ps);
        if (window) video.present(dc);
        EndPaint(hwnd,&ps);
        return 0;
    }
    case WM_ERASEBKGND: return 1;
    }
    return DefWindowProcW(hwnd,msg,key,param);
}
RECT desiredWindow() {
    int scale = settings.resolution == 0 ? 1 : settings.resolution == 2 ? 2 : settings.resolution == 4 ? 4 : 3;
    RECT rect{0,0,320*scale,240*scale};
    AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
    RECT work{};
    if (SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0)) {
        rect.right=std::min(rect.right,work.right-work.left+rect.left);
        rect.bottom=std::min(rect.bottom,work.bottom-work.top+rect.top);
    }
    return rect;
}
void createWindow() {
    SetProcessDPIAware();
    WNDCLASSW wc{};
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.hIcon=LoadIconW(wc.hInstance,MAKEINTRESOURCEW(101));
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.lpszClassName=GAME_ID;
    wc.lpfnWndProc=onMessage;
    if (!RegisterClassW(&wc)) throw std::runtime_error("Could not register window");
    RECT rect=desiredWindow();
    window=CreateWindowW(wc.lpszClassName,GAME_NAME,WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,
        rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,wc.hInstance,nullptr);
    if (!window) throw std::runtime_error("Could not open window");
    SetWindowTextW(window,GAME_ID L"   |   " GAME_NAME);
#ifdef ENGLISH_TEXT
    SetWindowTextW(window,gameTitle().c_str());
#endif
    ShowWindow(window,SW_SHOW);
    if (settings.fullscreen) toggleFullscreen();
}

Sound sound;
size_t submitAudio(const int16_t* samples, size_t count) {
    return sound.submit(samples,count,rate,forceMute || settings.muted ? 0 : outputVolume());
}

Pad pads[4];
int16_t inputState(unsigned port,unsigned dev,unsigned index,unsigned id) {
    if (port >= 4) return 0;
    auto &pad=pads[port];
    if (dev == RETRO_DEVICE_ANALOG && index<2 && id<2) return pad.axes[index][id];
    if (dev != RETRO_DEVICE_JOYPAD) return 0;
    return id==RETRO_DEVICE_ID_JOYPAD_MASK ? int16_t(pad.bits) :
        id<16 ? int16_t((pad.bits>>id)&1) : 0;
}

void updateTiming(const retro_system_av_info &av) {
    if (av.timing.sample_rate >= 4000 && av.timing.sample_rate <= 96000) rate=av.timing.sample_rate;
    if (av.timing.fps >= 20 && av.timing.fps <= 150) fps=av.timing.fps;
}

bool coreEnvironment(unsigned cmd, void *data) {
    switch(cmd) {
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        if (!data) return true;
        auto &var=*static_cast<retro_variable *>(data);
        const std::string_view key(var.key);
        if (key=="parallel-n64-gfxplugin") var.value="angrylion";
        else if (key=="parallel-n64-rspplugin") var.value="cxd4";
        // The game's standard audio lists can use the core's faster mixer.
        // Keep the original RSP path for graphics and texture translation.
        else if (key=="parallel-n64-send_allist_to_hle_rsp") var.value="hle";
        else if (key=="parallel-n64-cpucore") var.value="petal";
        else if (key=="parallel-n64-angrylion-multithread")
            var.value=SDL_GetCPUCount()>=8 ? "6" : SDL_GetCPUCount()>=4 ? "4" : "2";
        else if (key=="parallel-n64-pak1") var.value="memory";
        else if (key=="parallel-n64-astick-deadzone") var.value="0";
        else { var.value=nullptr; return false; }
        return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *static_cast<bool *>(data)=false; return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *static_cast<const char **>(data)=saveDir.c_str(); return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        *static_cast<const char **>(data)=systemDir.c_str(); return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
        static_cast<retro_log_callback *>(data)->log=coreLog; return true;
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *static_cast<bool *>(data)=true; return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
        return *static_cast<const retro_pixel_format *>(data) == RETRO_PIXEL_FORMAT_XRGB8888;
    case RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE:
        *static_cast<int *>(data)=3; return true;
    case RETRO_ENVIRONMENT_SET_SYSTEM_AV_INFO:
        updateTiming(*static_cast<const retro_system_av_info *>(data)); return true;
    case RETRO_ENVIRONMENT_SET_MESSAGE:
        report("hardware: %s",static_cast<const retro_message *>(data)->msg); return true;
    case RETRO_ENVIRONMENT_SHUTDOWN:
        stopped=true; return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
    case RETRO_ENVIRONMENT_SET_VARIABLES:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
        return true;
    default: return false;
    }
}

struct Library {
    HMODULE handle;
    explicit Library(const fs::path &path) {
        handle=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!handle) throw std::runtime_error("Cannot load bin/"+utf8(path.filename())+
            " (Windows error "+std::to_string(GetLastError())+")");
    }
    template<class T> T symbol(const char *name) const {
        auto p=GetProcAddress(handle,name);
        if (!p) throw std::runtime_error(std::string("Missing DLL export ")+name);
        T result;
        static_assert(sizeof result == sizeof p);
        memcpy(&result,&p,sizeof p);
        return result;
    }
    ~Library(){ FreeLibrary(handle); }
};

struct Runtime {
    Library core;
    SdlPads controllers;
    bool connected[4]{};

    void updateControllers(bool initial=false) {
        controllers.update();
        const bool focus=window && window==GetForegroundWindow();
        controls.sample(controllers,settings,focus);
        for (unsigned port=0;port<4;++port) {
            bool active=!port || controllers.connected(physicalPort(port,settings));
            if (initial || connected[port]!=active) {
                connected[port]=active;
                set_controller_port_device(port,active ? RETRO_DEVICE_JOYPAD : RETRO_DEVICE_NONE);
            }
            pads[port].poll(port,controls,settings,focus && !overlay.open && !controls.chord && !controls.pressed[27]);
        }
    }

    uint32_t (*programError)()=core.symbol<uint32_t (*)()>("n64_program_error");
    void (*releaseCode)()=core.symbol<void (*)()>("n64_release");
    bool initialized=false, loaded=false;
    void *sram=nullptr;
    size_t size=0;
    bytes previous;
    bool saveExists=false;
    fs::path savePath=profile/L"saves"/(std::wstring(GAME_CART_ID)+L".srm");
    storage::Session session{profile};
#define LOAD(name) decltype(&retro_##name) name=core.symbol<decltype(&retro_##name)>("retro_" #name)
    LOAD(api_version);
    LOAD(set_environment);
    LOAD(set_video_refresh);
    LOAD(set_audio_sample);
    LOAD(set_audio_sample_batch);
    LOAD(set_input_poll);
    LOAD(set_input_state);
    LOAD(init);
    LOAD(deinit);
    LOAD(load_game);
    LOAD(unload_game);
    LOAD(get_system_av_info);
    LOAD(set_controller_port_device);
    LOAD(get_memory_data);
    LOAD(get_memory_size);
    LOAD(run);
#undef LOAD

    explicit Runtime(const fs::path &bin) : core(bin/L"core.dll") {
        if (api_version() != RETRO_API_VERSION) throw std::runtime_error("Incompatible hardware runtime");
        logfile = _wfopen((profile/L"operations"/L"session.log").c_str(), L"wb");
    }

    void start(bytes &rom) {
        // This core uses a fixed save layout for cartridges. Check the
        // locked profile before opening the cartridge or starting the CPU.
        size=get_memory_size(RETRO_MEMORY_SAVE_RAM);
        if (!size || size>(1<<20)) throw std::runtime_error("Unexpected save format");
        if ((saveExists=fs::exists(savePath))) {
            if (fs::file_size(savePath)!=size)
                throw std::runtime_error("Existing save has the wrong size and was preserved");
            previous=readFile(savePath,size);
            if (previous.size()!=size)
                throw std::runtime_error("Existing save changed while reading");
        } else previous.resize(size);
        auto prepare=core.symbol<int (*)(const uint8_t*,size_t)>("n64_prepare");
        if (!prepare(rom.data(),rom.size()))
            throw std::runtime_error("Could not recompile the verified cartridge into memory");
        set_environment(coreEnvironment);
        set_video_refresh([](const void *pixels,unsigned w,unsigned h,size_t pitch){
            video.refresh(pixels,w,h,pitch);
        });
        set_audio_sample_batch([](const int16_t *data,size_t n){return submitAudio(data,n);});
        set_audio_sample([](int16_t left,int16_t right){
            const int16_t pair[]{left,right};
            submitAudio(pair,1);
        });
        set_input_poll([]{});
        set_input_state(inputState);
        init();
        initialized=true;
        // This pinned core consumes game->data before attempting path loading.
        // Keep the cartridge in memory so the bytes hashed are the bytes played.
        retro_game_info game{"verified.z64",rom.data(),rom.size(),nullptr};
        if (!load_game(&game)) throw std::runtime_error("Hardware runtime refused the verified cartridge");
        loaded=true;
#ifdef ENGLISH_TEXT
        if (settings.englishText) {
            using Listener=void (*)(uint32_t*,unsigned);
            auto bind=core.symbol<void (*)(Listener,Listener)>("n64_before_graphics");
            bind(language::beforeGraphics,language::afterGraphics);
        }
#endif
        SDL_SetMainReady();
        if (!forceMute && SDL_InitSubSystem(SDL_INIT_AUDIO))
            report("audio_init_error=%s",SDL_GetError());
        if (!controllers.open()) report("Controller initialization failed: %s. Keyboard available.", SDL_GetError());
        updateControllers(true);
        retro_system_av_info av{};
        get_system_av_info(&av);
        updateTiming(av);
        sram=get_memory_data(RETRO_MEMORY_SAVE_RAM);
        if (!sram || size!=get_memory_size(RETRO_MEMORY_SAVE_RAM))
            throw std::runtime_error("Unexpected save format");
        if (saveExists) memcpy(sram,previous.data(),size);
    }

    void save() {
        if (saveExists && !memcmp(sram,previous.data(),size)) return;
        auto pending=savePath;
        pending += L".tmp";
        std::ofstream out(pending,std::ios::binary);
        out.write(static_cast<const char *>(sram),size);
        out.close();
        if (!out || !MoveFileExW(pending.c_str(),savePath.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Could not commit save. The previous save was preserved.");
        saveExists=true;
        memcpy(previous.data(),sram,size);
    }
    ~Runtime() {
        if (loaded) unload_game();
        if (initialized) deinit();
        releaseCode();
    }
};

fs::path pickFolder() {
    struct Apartment {
        HRESULT hr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
        ~Apartment(){ if (SUCCEEDED(hr)) CoUninitialize(); }
    } apartment;
    IFileOpenDialog* raw=nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&raw))))
        throw std::runtime_error("Cannot open the Windows folder picker");
    auto release=[](auto* obj){ obj->Release(); };
    std::unique_ptr<IFileOpenDialog,decltype(release)> picker(raw,release);
    FILEOPENDIALOGOPTIONS flags{};
    if (FAILED(picker->GetOptions(&flags)) ||
        FAILED(picker->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR)))
        throw std::runtime_error("Could not select folders");
    picker->SetTitle(L"Change data directory");
    picker->SetOkButtonLabel(L"Choose folder");
    IShellItem* initial=nullptr;
    if (SUCCEEDED(SHCreateItemFromParsingName(profile.c_str(),nullptr,IID_PPV_ARGS(&initial)))) {
        picker->SetFolder(initial);
        initial->Release();
    }
    const auto result=picker->Show(window);
    if (result==HRESULT_FROM_WIN32(ERROR_CANCELLED)) return {};
    IShellItem* item=nullptr;
    if (FAILED(result) || FAILED(picker->GetResult(&item)))
        throw std::runtime_error("Could not read the selected folder");
    std::unique_ptr<IShellItem,decltype(release)> choice(item,release);
    PWSTR name=nullptr;
    if (FAILED(choice->GetDisplayName(SIGDN_FILESYSPATH,&name)))
        throw std::runtime_error("Choose a filesystem folder");
    std::unique_ptr<wchar_t,decltype(&CoTaskMemFree)> path(name,CoTaskMemFree);
    return path.get();
}

void updateMenu(Runtime& runtime) {
    auto before=settings;
    bool wasPaused=overlay.paused;
    RECT client{};
    GetClientRect(window,&client);
    bool focus=window==GetForegroundWindow();
    int w=client.right, h=client.bottom;
    auto action=overlay.frame(controls,settings,focus,w,h,video.rgb.data(),video.width,video.height);
    controls.endFrame(overlay.paused);
    if (!wasPaused && overlay.paused) sound.close();
    if (action==menu::Action::quit) stopped=true;
    if (action==menu::Action::choose || action==menu::Action::relocate) {
        auto& ui=menu::detail::info;
        if (ui.managed) return;
        try {
            ui.notice.clear();
            if (action==menu::Action::choose) {
                destination=pickFolder();
                controls.unfocus();
                if (destination.empty() || storage::same(profile,destination)) return;
                ui.destination=storage::display(destination);
                menu::detail::selection.show(menu::detail::Dialog::storage);
            } else if (!destination.empty()) {
                runtime.save();
                restartRom=storage::migrate(profile,destination,editions(),ui.cartridge,romPath,
                                            runtime.size,settings,ui.englishText,readCartridge);
                if (!restartRom.empty()) stopped=true;
            }
        } catch (const fs::filesystem_error& e) {
            ui.notice="Check the directory and its permissions.";
            report("Storage: %s",e.what());
        } catch (const std::exception& e) {
            ui.notice=e.what();
            report("Storage: %s",e.what());
        }
        return;
    }
    if (settings==before) return;
    if (before.fullscreen!=settings.fullscreen) toggleFullscreen();
#ifdef ENGLISH_TEXT
    if (before.englishText!=settings.englishText) {
        try {
            runtime.save();
            saveSettings(profile/"settings.json",settings,menu::detail::info.englishText);
            restartRom=romPath;
            restartPortable=portable;
            stopped=true;
        } catch (const std::exception& error) {
            settings=before;
            menu::detail::info.saveFailed=true;
            report("Cannot switch languages: %s",error.what());
        }
        return;
    }
#endif
    // Preserve a manually resized window across fullscreen transitions.
    static bool pendingSize=false;
    pendingSize|=settings.resolution!=before.resolution;
    if (!settings.fullscreen && pendingSize) {
        pendingSize=false;
        RECT rect=desiredWindow();
        if (IsZoomed(window)) ShowWindow(window,SW_RESTORE);
        SetWindowPos(window,nullptr,0,0,rect.right-rect.left,rect.bottom-rect.top,SWP_NOZORDER|SWP_NOMOVE);
    }
    auto& info=menu::detail::info;
    try {
        saveSettings(profile/"settings.json",settings,info.englishText);
        info.saveFailed=false;
    } catch (const std::exception& error) {
        info.saveFailed=true;
        report("Cannot save settings: %s",error.what());
    }
}

int play(bytes &rom) {
    wchar_t exe[32768]{};
    if (!GetModuleFileNameW(nullptr,exe,ARRAYSIZE(exe))) throw std::runtime_error("Cannot locate application");
    Runtime runtime(fs::path(exe).parent_path()/L"bin");
#ifdef ENGLISH_TEXT
    if (settings.englishText) language::prepare(rom.data(),rom.size());
#endif
    runtime.start(rom);
    createWindow();
    auto deadline=steady_clock::now();
    auto nextSave=deadline+seconds(10);
    struct Timer {
        Timer() { timeBeginPeriod(1); }
        ~Timer() { timeEndPeriod(1); }
    } timer;
    while (!stopped) {
        MSG msg;
        while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (stopped) break;
        runtime.updateControllers();
        updateMenu(runtime);
        if (stopped) break;
        if (!overlay.paused) {
#ifdef ENGLISH_TEXT
            if (settings.englishText)
                language::beforeFrame(static_cast<uint32_t*>(runtime.get_memory_data(RETRO_MEMORY_SYSTEM_RAM)),
                                      runtime.get_memory_size(RETRO_MEMORY_SYSTEM_RAM));
#endif
            runtime.run();
            if (auto pc=runtime.programError()) {
                char message[128];
                std::snprintf(message,sizeof(message),
                    "No native translation at %08X. Execution stopped. Your last save was preserved.",pc);
                throw std::runtime_error(message);
            }
        }
        if (video.unsupported) throw std::runtime_error("Unsupported hardware framebuffer");
        InvalidateRect(window,nullptr,FALSE);
        UpdateWindow(window);
        deadline+=duration_cast<steady_clock::duration>(duration<double>(sound.frameTime(fps)));
        auto now=steady_clock::now();
        if (now >= nextSave) {
            runtime.save();
            nextSave=now+seconds(10);
        }
        // Limit catch-up to one field after a stall.
        if (deadline < now-milliseconds(17)) deadline=now;
        else if (deadline > now) {
            auto delay=duration_cast<milliseconds>(deadline-now).count();
            if (delay) Sleep(DWORD(delay));
        }
    }
    if (restartRom.empty()) runtime.save();
    return 0;
}
} // namespace

int wmain(int argc,wchar_t **argv) {
    int result=0;
    try {
        parseOptions(argc,argv);
        locateProfile();
        if (romPath.empty() && !chooseROM()) return 0;
        romPath=fs::absolute(romPath);
        auto rom=readCartridge(romPath);
        openProfile();
        result=play(rom);
    } catch (const std::exception &e) {
        report("error=%s",e.what());
        wchar_t message[1024]{};
        MultiByteToWideChar(CP_UTF8,0,e.what(),-1,message,ARRAYSIZE(message));
        MessageBoxW(window,message,GAME_NAME,MB_ICONERROR);
        result=1;
    }
    if (sound.underruns()) report("audio_underruns=%u",sound.underruns());
    sound.close();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    overlay.release();
    if (window) DestroyWindow(window);
    if (logfile) fclose(logfile);
    if (!result && !restartRom.empty()) {
        try { storage::restart(restartRom,restartPortable); }
        catch (const std::exception& e) {
            MessageBoxA(nullptr,e.what(),"Storage",MB_OK|MB_ICONERROR);
            return 1;
        }
    }
    return result;
}
