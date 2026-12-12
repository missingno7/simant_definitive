#include "play.hpp"
#include "simant/mixer.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <iostream>

namespace {
using namespace play;

void check(bool success) {
    if (!success) throw simant::Fault(std::string("SDL3: ")+SDL_GetError());
}

class Texture {
    std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> texture{nullptr,SDL_DestroyTexture};
    int w{},h{};
public:
    void paint(SDL_Renderer* renderer,const Image& image,int x,int y,int k,bool alpha) {
        if (image.w!=w || image.h!=h) {
            w=image.w;
            h=image.h;
            texture.reset(SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,w,h));
            check(texture!=nullptr);
            check(SDL_SetTextureScaleMode(texture.get(),SDL_SCALEMODE_NEAREST));
            check(SDL_SetTextureBlendMode(texture.get(),alpha ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE));
        }
        check(SDL_UpdateTexture(texture.get(),nullptr,image.pixels.data(),w*4));
        SDL_FRect dst{float(x),float(y),float(w*k),float(h*k)};
        check(SDL_RenderTexture(renderer,texture.get(),nullptr,&dst));
    }
};

struct Audio {
    simant::audio::Mixer mixer;
    std::unique_ptr<SDL_AudioStream,decltype(&SDL_DestroyAudioStream)> stream{nullptr,SDL_DestroyAudioStream};
    simant::u32 tick{};
    std::vector<Byte> samples;

    explicit Audio(const simant::audio::Bank& bank) : mixer(bank) {
        const SDL_AudioSpec format{SDL_AUDIO_U8,1,(14318180+6*214)/(12*214)};
        stream.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&format,nullptr,nullptr));
        check(stream && SDL_ResumeAudioStreamDevice(stream.get()));
    }

    void flush(Session& session,bool startup=false) {
        auto advance=[&](simant::u32 now) {
            samples.resize(mixer.frames(now-tick));
            tick=now;
            if (samples.empty()) return;
            mixer.mix(samples);
            if (!startup) check(SDL_PutAudioStreamData(stream.get(),samples.data(),static_cast<int>(samples.size())));
        };
        for (const auto& request:session.audio()) {
            if (request.api=="snd_init_driver_once") tick=request.tick;
            advance(request.tick);
            mixer.dispatch(request);
        }
        advance(simant::progress(session.game()).logical_ticks);
    }
};

void run(const std::filesystem::path& dir,int mode,unsigned seed,int frames) {
    const Assets assets(dir);
    Type type;
    const simant::audio::Bank bank(simant::resources::read_database(dir,"SOUND"));
    Session session(assets,mode,seed,&bank.data);
    Audio audio(bank);
    audio.flush(session,true);
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("SimAnt Definitive",1280,720,SDL_WINDOW_HIGH_PIXEL_DENSITY|SDL_WINDOW_RESIZABLE),
        SDL_DestroyWindow);
    check(window && SDL_SetWindowMinimumSize(window.get(),1280,720));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    check(renderer!=nullptr);
    Texture world,overlay;
    View v{1280,720};
    bool pinned=false;
    double credit=0;
    auto last=SDL_GetTicksNS();
    const auto& g=session.game();
    while (frames!=0) {
        const auto before=simant::progress(g).logical_ticks;
        const auto now=SDL_GetTicksNS();
        credit+=static_cast<double>(now-last)*14318180.0/(12*65536*1e9);
        last=now;
        int w=0,h=0;
        check(SDL_GetWindowSize(window.get(),&w,&h));
        check(SDL_GetWindowSizeInPixels(window.get(),&v.width,&v.height));
        v.display_scale=SDL_GetWindowDisplayScale(window.get());
        auto point=[&](float x,float y) {
            v.mouse_x=static_cast<int>(x*float(v.width)/float(std::max(1,w)));
            v.mouse_y=static_cast<int>(y*float(v.height)/float(std::max(1,h)));
        };
        auto apply=[&](const Action& action) {
            pinned=false;
            if (const auto* c=std::get_if<Command>(&action)) session.issue(*c);
            else switch (std::get<Local>(action)) {
            case Local::sound: {
                const auto state=simant::logical_view(g);
                const bool on=state.sound_effects || state.music;
                if (state.music==on) session.issue({K::option_toggle,1});
                if (state.sound_effects==on) session.issue({K::option_toggle,2});
                break;
            }
            case Local::zoom_in: case Local::zoom_out: {
                const int delta=std::get<Local>(action)==Local::zoom_in ? 1 : -1;
                v.zoom=std::clamp(layout(type,session,v).zoom+delta,1,10);
                break;
            }
            case Local::none: break;
            }
        };
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type==SDL_EVENT_QUIT || event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) return;
            if (event.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) pinned=false;
            if (event.type==SDL_EVENT_MOUSE_MOTION && !pinned) point(event.motion.x,event.motion.y);
            if (event.type==SDL_EVENT_WINDOW_MOUSE_LEAVE && !pinned) v.mouse_x=-1;
            if (event.type==SDL_EVENT_MOUSE_WHEEL && !in_yard(g) && event.wheel.y!=0)
                apply(event.wheel.y>0 ? Local::zoom_in : Local::zoom_out);
            if (event.type==SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const auto anchor=v;
                point(event.button.x,event.button.y);
                if (event.button.button==SDL_BUTTON_RIGHT) {
                    pinned=!pinned && layout(type,session,v).menu.w>0;
                } else if (event.button.button==SDL_BUTTON_LEFT) {
                    const auto l=layout(type,session,pinned ? anchor : v);
                    if (!pinned || l.menu.contains(v.mouse_x,v.mouse_y)) apply(l.click(v.mouse_x,v.mouse_y));
                    pinned=false;
                }
            }
            if (event.type!=SDL_EVENT_KEY_DOWN || event.key.repeat) continue;
            const auto key=event.key.key;
            if (key==SDLK_F11) {
                check(SDL_SetWindowFullscreen(window.get(),!(SDL_GetWindowFlags(window.get())&SDL_WINDOW_FULLSCREEN)));
            } else if (key==SDLK_ESCAPE) {
                pinned=false;
                if (simant::tools(g).exchanging) session.issue({K::exchange_begin_or_cancel});
            } else if (key==SDLK_LEFT || key==SDLK_RIGHT || key==SDLK_UP || key==SDLK_DOWN) {
                if (!in_yard(g)) session.issue({K::scroll,simant::i16::wrap((key==SDLK_RIGHT)-(key==SDLK_LEFT)),
                                               simant::i16::wrap((key==SDLK_DOWN)-(key==SDLK_UP))});
            } else {
                std::string name=SDL_GetKeyName(key);
                if (key==SDLK_2 && (event.key.mod&SDL_KMOD_SHIFT)) name="Shift 2";
                apply(layout(type,session,v).shortcut(name));
            }
        }
        credit-=(simant::progress(g).logical_ticks-before).raw();
        while (credit>=0) {
            const auto tick=simant::progress(g).logical_ticks;
            if (!session.pass()) {
                std::cout << "Play stopped at a session decision: " << simant::pending_request(g)->content.text << '\n';
                return;
            }
            credit-=(simant::progress(g).logical_ticks-tick).raw();
            audio.flush(session);
        }
        audio.flush(session);
        if (!(SDL_GetWindowFlags(window.get())&SDL_WINDOW_MINIMIZED)) {
            const auto l=layout(type,session,v);
            auto frame=draw(assets,session,l);
            const auto area=frame.area;
            const SDL_Rect clip{area.x,area.y,area.w,area.h};
            check(SDL_RenderClear(renderer.get()));
            check(SDL_SetRenderClipRect(renderer.get(),&clip));
            world.paint(renderer.get(),frame.world,frame.x,frame.y,frame.zoom,false);
            check(SDL_SetRenderClipRect(renderer.get(),nullptr));
            overlay.paint(renderer.get(),frame.overlay,0,0,1,true);
            check(SDL_RenderPresent(renderer.get()));
        }
        if (frames>0) --frames;
        SDL_Delay(8);
    }
}
} // namespace

int main(int argc,char** argv) try {
    if (argc<2 || argc>5) throw simant::Fault("simant_game ASSETS [quick|tutorial|full|experimental] [SEED] [FRAMES]");
    check(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO));
    run(argv[1],mode_number(argc>2 ? argv[2] : "quick"),argc>3 ? static_cast<unsigned>(std::stoul(argv[3])) : 12345u,
        argc>4 ? std::stoi(argv[4]) : -1);
    SDL_Quit();
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    SDL_Quit();
    return 1;
}
