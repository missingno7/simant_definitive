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

    explicit Audio(const simant::audio::Bank& bank) : mixer(bank) {
        const SDL_AudioSpec format{SDL_AUDIO_U8,1,(14318180+6*214)/(12*214)};
        stream.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&format,nullptr,nullptr));
        check(stream && SDL_ResumeAudioStreamDevice(stream.get()));
    }

    void flush(Session& session,bool startup=false) {
        const auto requests=session.audio();
        if (startup && !requests.empty()) tick=requests.front().tick;
        auto advance=[&](simant::u32 now) {
            while (tick!=now) {
                const auto pcm=mixer.render_tick();
                ++tick;
                if (!startup) check(SDL_PutAudioStreamData(stream.get(),pcm.data(),static_cast<int>(pcm.size())));
            }
        };
        for (const auto& request:requests) {
            advance(request.tick);
            mixer.dispatch(request);
        }
        advance(simant::progress(session.game()).logical_ticks);
        mixer.finish_pass();
    }
};

void run(const std::filesystem::path& dir,int mode,unsigned seed,int frames) {
    const Assets assets(dir);
    Type type;
    const simant::audio::Bank bank(simant::resources::read_database(dir,"SOUND"));
    Session session(assets,mode,seed);
    Audio audio(bank);
    if (!session.choosing()) audio.flush(session,true);
    if (frames<0) {
        std::unique_ptr<char,decltype(&SDL_free)> path(SDL_GetPrefPath("SimAnt Definitive","Saves"),SDL_free);
        check(path!=nullptr);
        const std::string bytes(path.get());
        session.archive.directory=std::filesystem::path(std::u8string(bytes.begin(),bytes.end()));
        session.archive.refresh();
    }
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("SimAnt Definitive",1280,720,SDL_WINDOW_HIGH_PIXEL_DENSITY|SDL_WINDOW_RESIZABLE),
        SDL_DestroyWindow);
    check(window && SDL_SetWindowMinimumSize(window.get(),1280,720));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(
        SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    check(renderer!=nullptr);
    Texture world,overlay;
    View v{1280,720};
    bool pinned=false, writing=false;
    std::optional<Command> stroke;
    std::vector<simant::Point> visited;
    int triangle=-1, scroll_grip=-1;
    double credit=0;
    auto last=SDL_GetTicksNS();
    const auto& g=session.game();
    while (frames!=0) {
        const bool at_title=session.choosing() || session.ended();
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
        auto apply=[&](const Layout& l,const Action& action) {
            pinned=false;
            apply_action(session,v,l,action);
        };
        auto move=[&](const Layout& l) {
            if (scroll_grip>=0 && l.limit) {
                const int travel=l.rail.h-l.thumb.h;
                v.scroll=l.limit*std::clamp(v.mouse_y-l.rail.y-scroll_grip,0,travel)/travel;
            } else if (triangle>=0) {
                const auto t=l.triangles[static_cast<unsigned>(triangle)];
                const int y=std::clamp(v.mouse_y,t.y,t.bottom()-1);
                const int r=(y-t.y)*t.w/(2*(t.h-1));
                v.preview=l.drag(triangle,std::clamp(v.mouse_x,t.cx()-r,t.cx()+r),y);
            } else {
                const int reading=l.reading(v.mouse_x,v.mouse_y);
                if (reading>=0) v.marker=reading;
            }
        };
        auto cancel_drag=[&] {
            stroke.reset();
            visited.clear();
            v.preview.reset();
            triangle=scroll_grip=-1;
        };
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type==SDL_EVENT_QUIT || event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED) return;
            if (event.type==SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED || event.type==SDL_EVENT_WINDOW_FOCUS_LOST) {
                pinned=false;
                cancel_drag();
            }
            if (event.type==SDL_EVENT_MOUSE_MOTION && !pinned) {
                point(event.motion.x,event.motion.y);
                if (stroke) {
                    const auto l=layout(type,session,v);
                    if (!l.verbs.empty()) {
                        const auto& cell=l.verbs.front().command;
                        if (cell.kind==stroke->kind && (visited.empty() ?
                             cell.value!=stroke->value || cell.y!=stroke->y :
                             cell.value!=visited.back()[0] || cell.y!=visited.back()[1])) {
                            auto& point_on_path=visited.emplace_back();
                            point_on_path[0]=cell.value;
                            point_on_path[1]=cell.y;
                        }
                    }
                } else if (v.panel!=Panel::closed) move(layout(type,session,v));
            }
            if (event.type==SDL_EVENT_WINDOW_MOUSE_LEAVE && !pinned) v.mouse_x=-1;
            if (event.type==SDL_EVENT_MOUSE_WHEEL && event.wheel.y!=0 && triangle<0) {
                const auto l=layout(type,session,v);
                if (l.dock.contains(v.mouse_x,v.mouse_y))
                    apply(l,Select{Select::scroll,l.offset+(event.wheel.y>0 ? -1 : 1)*l.px(72)});
                else if (!session.choosing() && !session.ended() && !in_yard(g)) apply(l,event.wheel.y>0 ? Local::zoom_in : Local::zoom_out);
            }
            if (event.type==SDL_EVENT_MOUSE_BUTTON_UP && event.button.button==SDL_BUTTON_LEFT) {
                if (stroke) {
                    stroke->held_tiles=visited;
                    session.issue(*stroke);
                }
                if (triangle>=0) {
                    point(event.button.x,event.button.y);
                    move(layout(type,session,v));
                    if (v.preview) session.issue(*v.preview);
                }
                cancel_drag();
            }
            if (event.type==SDL_EVENT_MOUSE_BUTTON_DOWN) {
                const auto anchor=v;
                point(event.button.x,event.button.y);
                if (event.button.button==SDL_BUTTON_RIGHT) {
                    pinned=!pinned && layout(type,session,v).menu.w>0;
                } else if (event.button.button==SDL_BUTTON_LEFT) {
                    const auto l=layout(type,session,pinned ? anchor : v);
                    if (l.rail.contains(v.mouse_x,v.mouse_y)) {
                        scroll_grip=l.thumb.contains(v.mouse_x,v.mouse_y) ? v.mouse_y-l.thumb.y : l.thumb.h/2;
                        move(l);
                    } else if (!pinned || l.menu.contains(v.mouse_x,v.mouse_y)) {
                        if (l.viewport.contains(v.mouse_x,v.mouse_y))
                            for (int i=0;i<2;++i) if (l.drag(i,v.mouse_x,v.mouse_y)) triangle=i;
                        if (triangle>=0) move(l);
                        else {
                            const auto action=l.click(v.mouse_x,v.mouse_y);
                            const auto* command=std::get_if<Command>(&action);
                            if (command && command->kind>=K::experiment_wall && command->kind<=K::experiment_kill) {
                                stroke=*command;
                                stroke->reverse=(SDL_GetModState()&SDL_KMOD_SHIFT)!=0;
                            } else apply(l,action);
                        }
                    }
                    pinned=false;
                }
            }
            if (v.panel==Panel::pause && v.pending.kind==FileAction::name) {
                if (event.type==SDL_EVENT_TEXT_INPUT) {
                    const auto next=v.name+event.text.text;
                    try {
                        if (type.width({15},next)<=330) v.name=next;
                        else v.feedback="The name is too long";
                    } catch (const std::runtime_error& e) { v.feedback=e.what(); }
                }
                if (event.type==SDL_EVENT_KEY_DOWN) {
                    if (event.key.key==SDLK_ESCAPE) apply_file(session,v,{});
                    if (event.key.key==SDLK_RETURN && !v.name.empty()) apply_file(session,v,{FileAction::save});
                    if (event.key.key==SDLK_BACKSPACE && !v.name.empty()) {
                        while (!v.name.empty() && (static_cast<unsigned char>(v.name.back())&0xc0)==0x80) v.name.pop_back();
                        if (!v.name.empty()) v.name.pop_back();
                    }
                }
                continue;
            }
            if (event.type!=SDL_EVENT_KEY_DOWN || event.key.repeat) continue;
            const auto key=event.key.key;
            cancel_drag();
            if (key==SDLK_F11) {
                check(SDL_SetWindowFullscreen(window.get(),!(SDL_GetWindowFlags(window.get())&SDL_WINDOW_FULLSCREEN)));
            } else if (key==SDLK_ESCAPE) {
                pinned=false;
                if (v.chooser!=Local::none) v.chooser=Local::none;
                else if (v.panel==Panel::pause && v.pending.kind!=FileAction::cancel) apply_file(session,v,{});
                else if (v.inspection) v.inspection.reset();
                else if (v.definition) v.definition=0;
                else if (v.panel!=Panel::closed) apply(layout(type,session,v),Panel::closed);
                else if (session.choosing()) return;
                else if (session.ended()) apply(layout(type,session,v),Local::choose);
                else if (simant::tools(g).exchanging) session.issue({K::exchange_begin_or_cancel});
            } else if (key==SDLK_LEFT || key==SDLK_RIGHT || key==SDLK_UP || key==SDLK_DOWN) {
                v.location.reset();
                if (!session.choosing() && !session.ended() && !in_yard(g)) session.issue({K::scroll,simant::i16::wrap((key==SDLK_RIGHT)-(key==SDLK_LEFT)),
                                               simant::i16::wrap((key==SDLK_DOWN)-(key==SDLK_UP))});
            } else {
                std::string name=SDL_GetKeyName(key);
                if (key==SDLK_2 && (event.key.mod&SDL_KMOD_SHIFT)) name="Shift 2";
                const auto l=layout(type,session,v);
                if (key==SDLK_PAGEUP || key==SDLK_PAGEDOWN)
                    apply(l,Select{Select::scroll,l.offset+(key==SDLK_PAGEUP ? -1 : 1)*(l.viewport.h-l.px(50))});
                else apply(l,l.shortcut(name));
            }
        }
        const bool editing=v.panel==Panel::pause && v.pending.kind==FileAction::name;
        if (editing!=writing) {
            check(editing ? SDL_StartTextInput(window.get()) : SDL_StopTextInput(window.get()));
            writing=editing;
        }
        if (v.quit) return;
        if (stroke) credit=0;
        else if (at_title) {
            credit=0;
            if (!session.choosing() && !session.ended()) audio.flush(session,true);
        } else credit-=(simant::progress(g).logical_ticks-before).raw();
        while (!stroke && !session.choosing() && !session.ended() && credit>=0) {
            const auto tick=simant::progress(g).logical_ticks;
            if (!session.pass()) {
                if (session.ended()) {
                    v.panel=Panel::closed;
                    pinned=false;
                    cancel_drag();
                    break;
                }
                std::cout << "Play stopped at a session decision: " << simant::pending_request(g)->content.text << '\n';
                return;
            }
            credit-=(simant::progress(g).logical_ticks-tick).raw();
            audio.flush(session);
        }
        if (!session.choosing()) audio.flush(session);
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
    run(argv[1],argc>2 ? mode_number(argv[2]) : -1,argc>3 ? static_cast<unsigned>(std::stoul(argv[3])) : 12345u,
        argc>4 ? std::stoi(argv[4]) : -1);
    SDL_Quit();
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    SDL_Quit();
    return 1;
}
