#pragma once
#include "paint.hpp"
#include "world.hpp"
#include "output.hpp"
#include <array>

namespace painter {
using trial::Label;
using trial::Strings;
using trial::Pixel;
using trial::Display;
using trial::Session;
using std::string;
using std::string_view;

enum Id { none, world, minus, plus, reset, edge, unpin, transitions, attack, request,
          exchange, prey, statistics, firstSeries, range = firstSeries+10 };
struct Control {
    Id id;
    Box box;
    bool enabled;
};
struct Scroll {
    int offset{}, limit{};
    Box viewport{}, thumb{};
    void move(int delta) { offset=std::clamp(offset+delta,0,limit); }
    void fit(Box region, int height) {
        viewport=region;
        limit=std::max(0,height-region.h);
        move(0);
    }
};

struct Order {
    Label name, tip;
    simant::Command command;
    string_view status;
    bool enabled;
};
struct Bindings {
    std::vector<std::pair<Label,string>> fields;
    std::vector<std::array<string,3>> recent;
    std::vector<Order> orders;
    std::vector<std::pair<Label,std::array<int,2>>> table;
    string identity, loss;
    void read(const Session&, Strings);
};

class Screen {
public:
    explicit Screen(const trial::Script&);
    void run(unsigned step) { session.run_to(step); }
    void advance() { session.advance(); }
    void event(const SDL_Event&);
    trial::Frame frame(double fraction, Uint64 now);
    std::span<const Uint8> pixels() const;
    Box region(trial::Region) const;
    void verify(trial::Moment) const;
    void test_controls();

private:
    Session session;
    Display d;
    Strings tr;
    Bindings data;
    Text text;
    Surface back, front;
    std::vector<Uint8> terrain;
    trial::View view{};
    std::optional<trial::View> manual;
    Box window, map{}, clip{};
    int px(int n) const { return (n*d.scale+50)/100; }
    int grid(int n) const { return (n+px(4)-1)/px(4)*px(4); }
    int width(string_view s, int size, bool bold=false) { return text.width(s,{px(size),bold}); }

    std::vector<Control> controls;
    Id focus{}, hot{}, held{}, keyHeld{};
    bool keyboard{}, expanded{}, dragged{}, tipVisible{};
    Pixel pointer{-1,-1}, origin{};
    int baseWidth{}, inspector{}, period{}, listRow{};
    Scroll side, history, stats;
    Scroll* scrolling{};
    int grip{};
    int rangeIndex = -1;
    std::array<bool,10> shown{true,true};
    Uint64 hoverTime{};
    void activate(Id);
    void zoom(int,Pixel);
    void navigate(bool reverse);
    void move(Pixel,Uint64);
    Id hit(Pixel) const;
    const Control& control(Id) const;
    void reveal(Id);
    void scroll(Scroll&,int);

    std::vector<Block> blocks;
    std::optional<Block> tip;
    bool dirty = true, rebound = true, worldDirty = true;
    double fraction = -1;
    unsigned boundStep{};
    void updateView();
    void layout();
    void toolbar(Box);
    void inspect(Box);
    void dashboard(Box);
    void chart(Box);
    void table(Box);
    void tooltip();
    void scrollbar(Scroll&);
    void begin(Box,Color);
    void fill(Box,Color,int radius=0,int stroke=0);
    void line(int,int,int,int,Color,int thickness=2);
    void label(Box,string_view,int size=15,Color color=0xf2f6f7,bool bold=false,Align align=left);
    void widget(Id,Box,bool enabled=true);
    void button(Id,Box,string_view,bool enabled=true);
    void ring(Id,Box);
};
void replay(Screen&,const trial::Script&);
void offscreen();
} // namespace painter
