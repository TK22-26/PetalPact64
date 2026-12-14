// Linux x86-64 desktop host for a compiled NHFJ program and its hardware runtime.
#define RETRO_API
#include <SDL.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <fontconfig/fontconfig.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <openssl/sha.h>
#include <sys/file.h>
#include <unistd.h>
#include <codecvt>
#include <cstdarg>
#include <locale>
#include <thread>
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
SDL_Window *window = nullptr;
SDL_Renderer *renderer = nullptr;
SdlPads controllers;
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

std::string environment(const char *name) {
    const char *value = std::getenv(name);
    return value ? value : "";
}
std::string utf8(const std::wstring &text) {
    return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.to_bytes(text);
}

void parseOptions(int count, char **args) {
    for (int i=1; i<count; ++i) {
        std::string arg=args[i];
        if (arg == "--portable") { portable=true; continue; }
        if (arg == "--play") continue;
        if (!romPath.empty()) throw std::runtime_error("Choose one cartridge to play");
        if (arg == "--rom" && i+1<count) romPath=args[++i];
        else if (arg.starts_with("--rom=")) romPath=arg.substr(6);
        else if (!arg.empty() && arg[0]!='-') romPath=arg;
        else throw std::runtime_error("Use --play --rom followed by your cartridge path");
        if (romPath.empty()) throw std::runtime_error("Missing cartridge path");
    }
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
    uint8_t hash[SHA256_DIGEST_LENGTH];
    if (!SHA256(data.data(),data.size(),hash)) throw std::runtime_error("Could not verify cartridge");
    char digest[65]{};
    for (int i = 0; i < 32; ++i) sprintf(digest+2*i, "%02x", hash[i]);
    if (!expected.empty()) {
        if (digest!=expected) throw std::runtime_error("A cartridge does not match its edition");
        return data;
    }
    if (strcasecmp(digest, GAME_SHA256))
        throw std::runtime_error("Wrong cartridge or unsupported revision. See the supported ROM in the README.");
    return data;
}

std::vector<storage::Edition> editions() {
    return {{utf8(GAME_CART_ID),GAME_SHA256}};
}

void locateProfile() {
    fs::path fallback;
    auto assigned=environment("RECOMPLAUNCHER_DATA");
    fs::path local=environment("XDG_DATA_HOME");
    if (local.is_absolute()) fallback=local/utf8(GAME_ID);
    else if (auto home=environment("HOME"); !home.empty())
        fallback=fs::path(home)/".local"/"share"/utf8(GAME_ID);
    profile=storage::resolve(assigned,portable,fallback);
    menu::detail::info.managed=!assigned.empty();
    menu::detail::info.folder=storage::display(profile);
    if (romPath.empty()) romPath=storage::imported(profile,editions());
}

void openProfile() {
    storage::prepare(profile);
    saveDir = (profile/"saves").string();
    systemDir = (profile/"system").string();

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
    auto audioConfig = environment("JFG_MASTER_VOLUME_CONFIG");
    if (!audioConfig.empty()) {
        std::ifstream file{fs::path(audioConfig)};
        if (!file) throw std::runtime_error("Cannot open private audio config");
        std::string line;
        while (getline(file, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line == "muted=1") forceMute = true;
            if (line.starts_with("volume=")) overrideVolume = std::clamp(std::stoi(line.substr(7)),0,100);
        }
    }
}

void checkSDL(int result) {
    if (result < 0) throw std::runtime_error(SDL_GetError());
}

// Rasterize at the display resolution. Reuse the texture until the text or size changes.
struct DropPrompt {
    FT_Library library{};
    FT_Face face{};
    SDL_Texture *texture{};
    std::wstring line, previous;
    int width=0, height=0;
    void close() {
        if (texture) SDL_DestroyTexture(texture);
        if (face) FT_Done_Face(face);
        if (library) FT_Done_FreeType(library);
        texture=nullptr; face=nullptr; library=nullptr;
    }
    void open() {
        if (face) return;
        if (FT_Init_FreeType(&library)) throw std::runtime_error("Cannot initialize FreeType");
        FcPattern *query=FcNameParse(reinterpret_cast<const FcChar8 *>("sans-serif:weight=medium"));
        if (!query) throw std::runtime_error("Cannot configure the display font");
        FcConfigSubstitute(nullptr,query,FcMatchPattern);
        FcDefaultSubstitute(query);
        FcResult result;
        FcPattern *font=FcFontMatch(nullptr,query,&result);
        FcPatternDestroy(query);
        if (font) {
            FcChar8 *file=nullptr;
            int index=0;
            FcPatternGetInteger(font,FC_INDEX,0,&index);
            if (FcPatternGetString(font,FC_FILE,0,&file)==FcResultMatch)
                FT_New_Face(library,reinterpret_cast<const char *>(file),index,&face);
            FcPatternDestroy(font);
        }
        if (!face) throw std::runtime_error("Please install a sans-serif font such as DejaVu Sans");
    }
    void render(int w,int h) {
        open();
        if (texture) SDL_DestroyTexture(texture);
        texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,w,h);
        if (!texture) throw std::runtime_error(SDL_GetError());
        std::vector<uint32_t> pixels(size_t(w)*h,0xff1a1c1f);
        const auto& text=line;
        std::vector<std::wstring> lines;
        for (size_t i=0;;) {
            auto end=text.find(L'\n',i);
            lines.push_back(text.substr(i,end-i));
            if (end==std::wstring::npos) break;
            i=end+1;
        }
        std::vector<int> widths(lines.size());
        int spacing=0;
        for (int size=std::max(6,std::min(w/24,h/3));size>=6;--size) {
            if (FT_Set_Pixel_Sizes(face,0,size)) throw std::runtime_error("Cannot scale the display font");
            spacing=int(face->size->metrics.height>>6);
            for (size_t i=0;i<lines.size();++i) {
                widths[i]=0;
                for (wchar_t c:lines[i])
                    if (!FT_Load_Char(face,c,FT_LOAD_DEFAULT)) widths[i]+=int(face->glyph->advance.x>>6);
            }
            if (*std::max_element(widths.begin(),widths.end())<=w-w/24 && spacing*int(lines.size())<=h-4)
                break;
        }
        int baseline=(h-spacing*int(lines.size()))/2+int(face->size->metrics.ascender>>6);
        for (size_t i=0;i<lines.size();++i,baseline+=spacing) {
            int pen=(w-widths[i])/2;
            for (wchar_t c:lines[i]) {
                if (FT_Load_Char(face,c,FT_LOAD_RENDER)) continue;
                const auto &g=*face->glyph;
                for (unsigned y=0;y<g.bitmap.rows;++y) {
                    int row=baseline-g.bitmap_top+int(y);
                    if (row<0 || row>=h) continue;
                    auto src=g.bitmap.buffer+int(y)*g.bitmap.pitch;
                    for (unsigned x=0;x<g.bitmap.width;++x) {
                        int col=pen+g.bitmap_left+int(x);
                        if (col<0 || col>=w) continue;
                        int a=g.bitmap.pixel_mode==FT_PIXEL_MODE_MONO ? ((src[x/8] & (0x80>>(x%8)))?255:0) : src[x];
                        if (!a) continue;
                        auto blend=[a](int bg,int fg){return bg+(fg-bg)*a/255;};
                        pixels[size_t(row)*w+col]=0xff000000u | (blend(26,250)<<16)
                            | (blend(28,249)<<8) | blend(31,247);
                    }
                }
                pen+=int(g.advance.x>>6);
            }
        }
        checkSDL(SDL_UpdateTexture(texture,nullptr,pixels.data(),w*4));
        width=w; height=h; previous=line;
    }
    void draw(SDL_Rect area) {
        if (!texture || area.w!=width || area.h!=height || line!=previous) render(area.w,area.h);
        checkSDL(SDL_RenderCopy(renderer,texture,nullptr,&area));
    }
} prompt;

std::string title() {
    auto name=utf8(GAME_ID L"   |   " GAME_NAME);
#ifdef ENGLISH_TEXT
    name+=settings.englishText ? "   [F2: Japanese]" : "   [F2: English]";
#endif
    return name;
}

void createWindow(int w,int h) {
    SDL_Rect work{};
    if (SDL_GetDisplayUsableBounds(0,&work)==0) {
        w=std::min(w,work.w);
        h=std::min(h,std::max(240,work.h-40));
    }
    window=SDL_CreateWindow(title().c_str(),SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,w,h,
        SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
    if (!window) throw std::runtime_error(SDL_GetError());
    static uint32_t pixels[]{
#include "icon.inc"
    };
    if (auto* icon=SDL_CreateRGBSurfaceWithFormatFrom(pixels,64,64,32,256,SDL_PIXELFORMAT_ARGB8888)) {
        SDL_SetWindowIcon(window,icon);
        SDL_FreeSurface(icon);
    }
    SDL_SetWindowMinimumSize(window,320,240);
    renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED);
    if (!renderer) renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    if (!renderer) throw std::runtime_error(SDL_GetError());
}

void destroyWindow() {
    prompt.close();
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    renderer=nullptr; window=nullptr;
}

bool chooseROM() {
    createWindow(740,300);
    prompt.line=GAME_NAME L"\n\nDrop a .z64, .n64 or .v64 cartridge here to play.\nEsc to close";
    SDL_EventState(SDL_DROPFILE,SDL_ENABLE);
    SDL_Event event{};
    for (;;) {
        int w,h;
        checkSDL(SDL_GetRendererOutputSize(renderer,&w,&h));
        if (w>0 && h>0) {
            prompt.draw({0,0,w,h});
            SDL_RenderPresent(renderer);
        }
        if (!SDL_WaitEvent(&event)) throw std::runtime_error(SDL_GetError());
        if (event.type==SDL_QUIT || (event.type==SDL_KEYDOWN && event.key.keysym.sym==SDLK_ESCAPE))
            return false;
        if (event.type==SDL_DROPFILE) {
            romPath=event.drop.file;
            SDL_free(event.drop.file);
            prompt.line.clear();
            destroyWindow();
            return true;
        }
    }
}

void toggleFullscreen() {
    const bool full=SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN;
    if (SDL_SetWindowFullscreen(window,full ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP))
        report("fullscreen unavailable: %s",SDL_GetError());
}

// Bindings use the same key IDs on Windows and Linux.
int keyId(SDL_Keycode key) {
    if (key>=SDLK_a && key<=SDLK_z) return 'A'+key-SDLK_a;
    if (key>=SDLK_0 && key<=SDLK_9) return key;
    if (key>=SDLK_F1 && key<=SDLK_F12) return 112+key-SDLK_F1;
    if (key>=SDLK_KP_1 && key<=SDLK_KP_9) return 97+key-SDLK_KP_1;
    switch (key) {
    case SDLK_ESCAPE: case SDLK_BACKSPACE: case SDLK_TAB:
    case SDLK_RETURN: case SDLK_SPACE: return key;
    case SDLK_KP_ENTER: return 13;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return 16;
    case SDLK_LCTRL: case SDLK_RCTRL: return 17;
    case SDLK_LALT: case SDLK_RALT: return 18;
    case SDLK_CAPSLOCK: return 20;
    case SDLK_PAGEUP: return 33;
    case SDLK_PAGEDOWN: return 34;
    case SDLK_END: return 35;
    case SDLK_HOME: return 36;
    case SDLK_LEFT: return 37;
    case SDLK_UP: return 38;
    case SDLK_RIGHT: return 39;
    case SDLK_DOWN: return 40;
    case SDLK_INSERT: return 45;
    case SDLK_DELETE: return 46;
    case SDLK_KP_0: return 96;
    case SDLK_KP_MULTIPLY: return 106;
    case SDLK_KP_PLUS: return 107;
    case SDLK_KP_MINUS: return 109;
    case SDLK_KP_PERIOD: return 110;
    case SDLK_KP_DIVIDE: return 111;
    case SDLK_SEMICOLON: return 186;
    case SDLK_EQUALS: return 187;
    case SDLK_COMMA: return 188;
    case SDLK_MINUS: return 189;
    case SDLK_PERIOD: return 190;
    case SDLK_SLASH: return 191;
    case SDLK_BACKQUOTE: return 192;
    case SDLK_LEFTBRACKET: return 219;
    case SDLK_BACKSLASH: return 220;
    case SDLK_RIGHTBRACKET: return 221;
    case SDLK_QUOTE: return 222;
    default: return 0;
    }
}

void events() {
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_QUIT: stopped=true; break;
        case SDL_DROPFILE: case SDL_DROPTEXT: SDL_free(event.drop.file); break;
        case SDL_WINDOWEVENT:
            if (event.window.event==SDL_WINDOWEVENT_FOCUS_LOST) controls.unfocus();
            break;
        case SDL_KEYDOWN: case SDL_KEYUP:
            if (!event.key.repeat) controls.key(keyId(event.key.keysym.sym),event.type==SDL_KEYDOWN);
            break;
        case SDL_MOUSEMOTION: case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: {
            int w,h;
            SDL_GetWindowSize(window,&w,&h);
            if (event.type==SDL_MOUSEMOTION) controls.point(event.motion.x,event.motion.y,w,h);
            else if (event.button.button==SDL_BUTTON_LEFT) {
                controls.point(event.button.x,event.button.y,w,h);
                controls.mouseDown=event.type==SDL_MOUSEBUTTONDOWN;
                controls.click|=controls.mouseDown;
            }
            break;
        }
        case SDL_MOUSEWHEEL: controls.wheel+=float(event.wheel.y); break;
        }
    }
}

struct Video {
    std::array<uint32_t, 2048*1536> rgb{};
    unsigned width = 0, height = 0;
    bool unsupported = false;

    SDL_Texture *texture=nullptr;
    int textureW=0,textureH=0;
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
    void present() {
        int outW,outH;
        checkSDL(SDL_GetRendererOutputSize(renderer,&outW,&outH));
        if (!outW || !outH) return;
        SDL_Surface* menu=overlay.open ? overlay.surface : nullptr;
        if (!menu && (!width || !height)) return;
        ScaledFrame image(rgb.data(),width,height,menu ? 2 : settings.filtering);
        int tw=menu ? menu->w : image.w, th=menu ? menu->h : image.h;
        if (!texture || textureW!=tw || textureH!=th) {
            if (texture) SDL_DestroyTexture(texture);
            texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,tw,th);
            if (!texture) throw std::runtime_error(SDL_GetError());
            checkSDL(SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_NONE));
            textureW=tw; textureH=th;
        }
        checkSDL(SDL_SetTextureScaleMode(texture,menu || settings.filtering!=2 ? SDL_ScaleModeLinear : SDL_ScaleModeNearest));
        if (menu) {
            checkSDL(SDL_UpdateTexture(texture,nullptr,menu->pixels,menu->pitch));
            checkSDL(SDL_RenderCopy(renderer,texture,nullptr,nullptr));
            SDL_RenderPresent(renderer);
            return;
        }
        checkSDL(SDL_UpdateTexture(texture,nullptr,image.data,tw*4));
        int w=std::min(outW,outH*4/3),h=w*3/4;
        if (w<=0 || h<=0) return;
        SDL_Rect frame{(outW-w)/2,(outH-h)/2,w,h};
        checkSDL(SDL_SetRenderDrawColor(renderer,0,0,0,255));
        checkSDL(SDL_RenderClear(renderer));
        checkSDL(SDL_RenderCopy(renderer,texture,nullptr,&frame));
        SDL_RenderPresent(renderer);
    }
} video;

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
    void *handle;
    explicit Library(const fs::path &path,int visibility=RTLD_LOCAL) {
        handle=dlopen(path.c_str(),RTLD_NOW|visibility);
        if (!handle) throw std::runtime_error(dlerror());
    }
    template<class T> T symbol(const char *name) const {
        auto p=dlsym(handle,name);
        if (!p) throw std::runtime_error(std::string("Missing library export ")+name);
        return reinterpret_cast<T>(p);
    }
    ~Library(){ dlclose(handle); }
};

struct Runtime {
    Library core;
    bool connected[4]{};
    uint32_t (*programError)()=core.symbol<uint32_t (*)()>("n64_program_error");
    void (*releaseCode)()=core.symbol<void (*)()>("n64_release");
    bool initialized=false, loaded=false;
    void *sram=nullptr;
    size_t size=0;
    bytes previous;
    bool saveExists=false;
    fs::path savePath=profile/"saves"/(utf8(GAME_CART_ID)+".srm");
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

    explicit Runtime(const fs::path &bin) : core(bin/"core.so",RTLD_GLOBAL) {
        if (api_version() != RETRO_API_VERSION) throw std::runtime_error("Incompatible hardware runtime");
        logfile = std::fopen((profile/"operations"/"session.log").c_str(),"wb");
    }

    void updatePads(bool initial=false) {
        controllers.update();
        const bool focus=window==SDL_GetKeyboardFocus();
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
        updatePads(true);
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
        pending += ".tmp";
        // A failed write must leave the previous save untouched.
        int fd=::open(pending.c_str(),O_WRONLY|O_CREAT|O_CLOEXEC|O_TRUNC|O_NOFOLLOW,0600);
        if (fd<0) throw std::runtime_error("Cannot open temporary save");
        bool ok=::write(fd,sram,size)==ssize_t(size) && ::fsync(fd)==0;
        if (::close(fd) || !ok || ::rename(pending.c_str(),savePath.c_str()))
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

// Load GTK only for the system folder picker. Headless sessions and players
// who never open the picker do not need GTK installed.
fs::path pickFolder() {
    static void* gtk=dlopen("libgtk-3.so.0",RTLD_NOW|RTLD_LOCAL);
    if (!gtk) throw std::runtime_error("Install the GTK 3 runtime to choose a directory");
    auto symbol=[](const char* name) {
        auto fn=dlsym(gtk,name);
        if (!fn) throw std::runtime_error("Incomplete GTK 3 installation");
        return fn;
    };
    auto init=reinterpret_cast<int(*)(int*,char***)>(symbol("gtk_init_check"));
    auto create=reinterpret_cast<void*(*)(const char*,void*,int,const char*,...)>(symbol("gtk_file_chooser_dialog_new"));
    auto setFolder=reinterpret_cast<int(*)(void*,const char*)>(symbol("gtk_file_chooser_set_current_folder"));
    auto above=reinterpret_cast<void(*)(void*,int)>(symbol("gtk_window_set_keep_above"));
    auto run=reinterpret_cast<int(*)(void*)>(symbol("gtk_dialog_run"));
    auto path=reinterpret_cast<char*(*)(void*)>(symbol("gtk_file_chooser_get_filename"));
    auto destroy=reinterpret_cast<void(*)(void*)>(symbol("gtk_widget_destroy"));
    auto pending=reinterpret_cast<int(*)()>(symbol("gtk_events_pending"));
    auto step=reinterpret_cast<int(*)()>(symbol("gtk_main_iteration"));
    auto release=reinterpret_cast<void(*)(void*)>(symbol("g_free"));
    if (!init(nullptr,nullptr)) throw std::runtime_error("Could not open a desktop folder picker");
    constexpr int selectFolder=2,accept=-3,cancel=-6;
    void* dialog=create("Change data directory",nullptr,selectFolder,"_Cancel",cancel,
                        "_Choose folder",accept,static_cast<const char*>(nullptr));
    if (!dialog) throw std::runtime_error("Could not create the folder picker");
    setFolder(dialog,profile.c_str());
    above(dialog,1);
    std::unique_ptr<char,decltype(release)> selected(run(dialog)==accept ? path(dialog) : nullptr,release);
    destroy(dialog);
    while (pending()) step();
    return selected ? fs::path(selected.get()) : fs::path();
}

void updateMenu(Runtime& runtime) {
    auto before=settings;
    bool wasPaused=overlay.paused;
    int w,h;
    SDL_GetWindowSize(window,&w,&h);
    bool focus=window==SDL_GetKeyboardFocus();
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
        int scale=settings.resolution==0 ? 1 : settings.resolution==1 ? 3 : settings.resolution;
        int width=320*scale, height=240*scale;
        SDL_Rect area{};
        if (SDL_GetDisplayUsableBounds(SDL_GetWindowDisplayIndex(window),&area)==0) {
            width=std::min(width,area.w);
            height=std::min(height,area.h);
        }
        SDL_RestoreWindow(window);
        SDL_SetWindowSize(window,width,height);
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
    Runtime runtime(fs::read_symlink("/proc/self/exe").parent_path()/"bin");
    int scale=settings.resolution==0 ? 1 : settings.resolution==2 ? 2 : settings.resolution==4 ? 4 : 3;
    int w=320*scale, h=240*scale;
    createWindow(w,h);
    if (settings.fullscreen) toggleFullscreen();
    if (!controllers.open()) report("controller_unavailable=%s",SDL_GetError());
    if (!forceMute && SDL_InitSubSystem(SDL_INIT_AUDIO))
        report("audio_init_error=%s",SDL_GetError());
#ifdef ENGLISH_TEXT
    if (settings.englishText) language::prepare(rom.data(),rom.size());
#endif
    runtime.start(rom);
    auto deadline=steady_clock::now();
    auto nextSave=deadline+seconds(10);
    while (!stopped) {
        events();
        if (stopped) break;
        runtime.updatePads();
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
        video.present();
        deadline+=duration_cast<steady_clock::duration>(duration<double>(sound.frameTime(fps)));
        auto now=steady_clock::now();
        if (now >= nextSave) {
            runtime.save();
            nextSave=now+seconds(10);
        }
        // Limit catch-up to one field after a stall.
        if (deadline < now-milliseconds(17)) deadline=now;
        else if (deadline > now) std::this_thread::sleep_until(deadline);
    }
    if (restartRom.empty()) runtime.save();
    return 0;
}
} // namespace

int main(int argc,char **argv) {
    int result=0;
    try {
        parseOptions(argc,argv);
        locateProfile();
        checkSDL(SDL_Init(SDL_INIT_VIDEO));
        if (!romPath.empty() || chooseROM()) {
            romPath=fs::absolute(romPath);
            auto rom=readCartridge(romPath);
            openProfile();
            result=play(rom);
        }
    } catch (const std::exception &e) {
        report("error=%s",e.what());
        if (SDL_WasInit(SDL_INIT_VIDEO) && (argc==1 || window))
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,utf8(GAME_NAME).c_str(),e.what(),window);
        result=1;
    }
    if (sound.underruns()) report("audio_underruns=%u",sound.underruns());
    sound.close();
    overlay.release();
    controllers.close();
    destroyWindow();
    SDL_Quit();
    if (logfile) fclose(logfile);
    if (!result && !restartRom.empty()) {
        try { storage::restart(restartRom,restartPortable); }
        catch (const std::exception& e) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Storage",e.what(),nullptr);
            return 1;
        }
    }
    return result;
}
