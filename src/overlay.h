#pragma once
#include "sdl_pad.h"
#include "game_menu.h"
#include "backends/imgui_impl_sdlrenderer2.h"
#include <chrono>
#include <iterator>

// Keep the in-game controls independent of gameplay bindings. A rebound
// Start, B or D-pad should never strand the player in a dialog.
struct GameInput {
    std::array<bool,256> held{}, pressed{}, keys{}, blocked{};
    std::array<PadState,4> pads{};
    std::array<ProfileId,4> profiles{};
    SDL_JoystickID instances[4]{-1,-1,-1,-1};
    bool reversed[4]{}, waitFaceRelease[4]{};
    uint32_t buttons=0, blockedButtons[4]{};
    bool chord=false, click=false, mouseDown=false;
    float mouseX=-1, mouseY=-1, wheel=0;
    bool directions[4]{};

    void key(int code, bool down) {
        if (code<=0 || code>=256) return;
        if (down && !held[code]) pressed[code]=true;
        held[code]=down;
    }
    void point(int x,int y,int w,int h) {
        if (w>0 && h>0) { mouseX=float(x)/w; mouseY=float(y)/h; }
    }
    void unfocus() {
        held.fill(false);
        pressed.fill(false);
        click=mouseDown=false;
        wheel=0;
    }
    void sample(const SdlPads& controllers, Settings& prefs, bool focus) {
        chord=false;
        buttons=0;
        std::fill(std::begin(directions),std::end(directions),false);
        // Migrate a legacy mapping to Player 1 even if that pad is not slot 0.
        if (prefs.device) prefs.setup(controllers.profile(prefs.device>0 ? prefs.device-1 : 0));
        for (unsigned i=0;i<pads.size();++i) {
            auto& p=pads[i];
            profiles[i]=controllers.profile(i);
            const auto& profile=prefs.setup(profiles[i]);
            p=focus ? controllers.state(i,profile.deadzone) : PadState{};
            if (instances[i]!=controllers.instance(i)) {
                instances[i]=controllers.instance(i);
                blockedButtons[i]=0;
                waitFaceRelease[i]=false;
            } else if (reversed[i]!=profile.reverse_ab) {
                // Don't turn a still-held Select into Cancel when toggling A/B.
                waitFaceRelease[i]=true;
            }
            reversed[i]=profile.reverse_ab;
            p.buttons=profile.buttons(p.buttons);
            if (!(p.buttons & 0x3000u)) waitFaceRelease[i]=false;
            if (waitFaceRelease[i]) p.buttons&=~0x3000u;
            chord|=p.chord;
            buttons|=p.buttons;
            directions[0]|=p.y < -16000; directions[1]|=p.y > 16000;
            directions[2]|=p.x < -16000; directions[3]|=p.x > 16000;
            blockedButtons[i]&=p.buttons;
        }
        for (unsigned k=0;k<keys.size();++k) {
            keys[k]=held[k] || pressed[k];
            blocked[k]=blocked[k] && keys[k];
        }
    }
    void endFrame(bool pause) {
        if (pause) {
            blocked=keys;
            for (unsigned i=0;i<pads.size();++i) blockedButtons[i]=pads[i].buttons;
        }
        pressed.fill(false);
        click=false;
        wheel=0;
    }
    void submit(ImGuiIO& io, const Settings& prefs) const {
        auto keyEvent=[&](int k,ImGuiKey id){ io.AddKeyEvent(id,keys[k]); };
        keyEvent(13,ImGuiKey_Enter); keyEvent(27,ImGuiKey_Escape);
        keyEvent(32,ImGuiKey_Space); keyEvent(33,ImGuiKey_PageUp); keyEvent(34,ImGuiKey_PageDown);
        keyEvent(37,ImGuiKey_LeftArrow); keyEvent(38,ImGuiKey_UpArrow);
        keyEvent(39,ImGuiKey_RightArrow); keyEvent(40,ImGuiKey_DownArrow);
        constexpr ImGuiKey dpad[]{ImGuiKey_GamepadDpadUp,ImGuiKey_GamepadDpadDown,
                                  ImGuiKey_GamepadDpadLeft,ImGuiKey_GamepadDpadRight};
        constexpr ImGuiKey stick[]{ImGuiKey_GamepadLStickUp,ImGuiKey_GamepadLStickDown,
                                   ImGuiKey_GamepadLStickLeft,ImGuiKey_GamepadLStickRight};
        for (int i=0;i<4;++i) {
            io.AddKeyEvent(dpad[i],(buttons & (1u<<i))!=0);
            io.AddKeyEvent(stick[i],directions[i]);
        }
        io.AddKeyEvent(ImGuiKey_GamepadL1,(buttons & (1u<<8))!=0);
        io.AddKeyEvent(ImGuiKey_GamepadR1,(buttons & (1u<<9))!=0);
        io.AddKeyEvent(ImGuiKey_GamepadFaceDown,(buttons & (1u<<12))!=0);
        io.AddKeyEvent(ImGuiKey_GamepadFaceRight,(buttons & (1u<<13))!=0);
        io.AddMousePosEvent(mouseX*io.DisplaySize.x,mouseY*io.DisplaySize.y);
        io.AddMouseButtonEvent(0,mouseDown || click);
        if (wheel) io.AddMouseWheelEvent(0,wheel);
        // Any pad may navigate. Only the selected physical pad may supply
        // a new binding. Never merge another player's held buttons into it.
        unsigned i=prefs.device>0 ? unsigned(prefs.device-1) : 0;
        menu::raw_input(keys,pads[i].buttons,profiles[i],instances[i]);
    }
};

struct Overlay {
    bool open=false, paused=false;
    SDL_Surface *surface=nullptr;
    SDL_Renderer *renderer=nullptr;
    ImGuiContext *context=nullptr;
    using Clock=std::chrono::steady_clock;
    Clock::time_point last{};
    void release(bool shutdown=true) {
        if (context) {
            ImGui::SetCurrentContext(context);
            if (ImGui::GetIO().BackendRendererUserData) ImGui_ImplSDLRenderer2_Shutdown();
            if (shutdown) {
                ImGui::DestroyContext(context);
                context=nullptr;
            }
        }
        if (renderer) { SDL_DestroyRenderer(renderer); renderer=nullptr; }
        if (surface) { SDL_FreeSurface(surface); surface=nullptr; }
    }
    void prepare(int w,int h) {
        if (surface && surface->w==w && surface->h==h) return;
        release(false);
        surface=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
        if (!surface || !(renderer=SDL_CreateSoftwareRenderer(surface))) throw std::runtime_error(SDL_GetError());
        if (context) {
            if (!ImGui_ImplSDLRenderer2_Init(renderer)) throw std::runtime_error("Could not resize settings");
            return;
        }
        IMGUI_CHECKVERSION();
        context=ImGui::CreateContext();
        auto& io=ImGui::GetIO();
        io.IniFilename=io.LogFilename=nullptr;
        io.BackendFlags|=ImGuiBackendFlags_HasGamepad;
        io.ConfigInputTrickleEventQueue=false;
        static const unsigned char fredoka[]{
#include "fredoka.inc"
        };
        ImFontConfig config;
        config.FontDataOwnedByAtlas=false;
        config.OversampleH=config.OversampleV=2;
        io.Fonts->AddFontFromMemoryTTF(const_cast<unsigned char*>(fredoka),sizeof fredoka,38,&config);
        if (!ImGui_ImplSDLRenderer2_Init(renderer)) throw std::runtime_error("Could not start the settings renderer");
    }
    menu::Action frame(GameInput& input,Settings& prefs,bool focus,int w,int h,
                       const uint32_t* pixels,int vw,int vh) {
        const bool first=!open;
        if (!open && (input.chord || input.pressed[27])) open=true;
        if (!menu::capturing()) {
            if (input.pressed[122]) prefs.fullscreen=!prefs.fullscreen;
            if (input.pressed[113] && menu::detail::info.englishText) open=true;
        }
        paused=open || (!focus && prefs.pause_inactive);
        if (!open || w<=0 || h<=0) return menu::Action::none;
        if (!first && input.chord && !menu::capturing()) {
            open=false;
            return menu::Action::resume;
        }
        // Use a logical 720p canvas even in the original 320 x 240 window.
        // Match the output aspect ratio, including 32:9 screens. Bound
        // allocations when dragging a window to an extreme aspect ratio.
        const int height=720, width=std::clamp(int(std::round(720.0*w/h)),320,3840);
        prepare(width,height);
        SDL_SetRenderDrawColor(renderer,0,0,0,255);
        SDL_RenderClear(renderer);
        if (vw && vh) {
            SDL_Texture *image=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,vw,vh);
            if (image) {
                int rw=std::min(width,height*4/3), rh=rw*3/4;
                SDL_Rect rect{(width-rw)/2,(height-rh)/2,rw,rh};
                SDL_SetTextureBlendMode(image,SDL_BLENDMODE_NONE);
                SDL_UpdateTexture(image,nullptr,pixels,vw*4);
                SDL_RenderCopy(renderer,image,nullptr,&rect);
                SDL_DestroyTexture(image);
            }
        }
        auto& io=ImGui::GetIO();
        io.DisplaySize={float(width),float(height)};
        const auto now=Clock::now();
        io.DeltaTime=first ? 1.f/60 : std::clamp(std::chrono::duration<float>(now-last).count(),.001f,.1f);
        last=now;
        input.submit(io,prefs);
        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui::NewFrame();
        auto action=menu::draw(prefs,first,input.chord);
        if (!menu::capturing() && menu::detail::info.englishText && input.pressed[113])
            menu::detail::selection.show(menu::detail::Dialog::language);
        ImGui::Render();
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData());
        SDL_RenderFlush(renderer);
        if (action==menu::Action::resume || action==menu::Action::quit) open=false;
        return action;
    }
};
