#pragma once
#include "data.hpp"
#include "text.hpp"
#include "output.hpp"
#include <SDL3/SDL_events.h>
#include <deque>
#include <cmath>

namespace ui {
using Color = Clay_Color;
using Box = Clay_BoundingBox;
using Axis = Clay_SizingAxis;
using Element = Clay_ElementDeclaration;

constexpr Color ink{235,241,241,255}, muted{167,185,192,255}, line{51,68,76,255},
    panel{25,36,43,255}, dark{17,26,32,255}, accent{114,222,193,255},
    gold{255,209,108,255}, coral{255,144,122,255}, active{36,71,69,255},
    lift{47,65,75,255}, dim{139,157,166,255}, hover{61,86,96,255};
constexpr Color colors[]{accent,coral,gold,{126,179,255,255},{214,162,255,255},
    {254,161,205,255},{188,225,120,255},{111,216,248,255},{228,230,242,255},{245,170,92,255}};

enum Control { none, world, zoomOut, zoomIn, reset, toggle, series0, range=series0+10,
               edge, unpin, attack, events=attack+4, details, stats };
inline Clay_ElementId id(int c) { return CLAY_IDI("control", c); }
inline Box bounds(int c) {
    auto el=Clay_GetElementData(id(c));
    if (!el.found) throw std::logic_error("Missing control " + std::to_string(c));
    return el.boundingBox;
}
inline SDL_Rect pixels(Box b) {
    int x=int(std::round(b.x)), y=int(std::round(b.y));
    return {x,y,int(std::round(b.x+b.width))-x,int(std::round(b.y+b.height))-y};
}

class Screen {
public:
    explicit Screen(const Script&);
    ~Screen();
    void dispatch(const SDL_Event&);
    void advance() { game.advance(); dirty=true; }
    Frame frame(double fraction, double seconds);
    std::span<const uint8_t> image() const;
    void testControls();
    void verify(Moment) const;
private:
    Session game;
    Strings tr;
    Display d;
    Data data;
    Fonts fonts;
    std::vector<char> memory;
    Clay_Context* context;
    std::deque<std::string> strings;
    Clay_RenderCommandArray commands{};
    using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
    Surface back, front;
    std::vector<uint8_t> terrain;
    View view{};
    double interpolation{1};
    bool manual{}, expanded{}, dirty{true}, keyboard{}, dragging{}, showTip{};
    int side, focus{}, down{}, hot{}, keyDown{}, span{};
    float wheel{};
    double hoverSince{}, time{};
    Clay_Vector2 pointer{-1,-1}, origin{};
    int baseWidth{};
    View panStart{};
    std::vector<int> tabs;
    Clay_Vector2 offsets[3]{};
    std::bitset<10> shown{3};

    uint16_t px(int n) const { return (n*d.scale+50)/100; }
    Axis fixed(int n) const { return CLAY_SIZING_FIXED(float(px(n))); }
    bool roomy() const { return d.height>=px(900); }
    bool small() const { return d.height<px(700); }
    bool narrow() const { return d.width-side<px(roomy()?960:864); }
    int minimum() const { return px(308); }
    int maximum() const;
    void layout();
    void text(SV, int size=14, Color=ink, bool bold=false, bool wrap=false);
    Element row(int height, int gap=8, int pad=0) const;
    Element column(Axis width, Axis height, int gap=0, int pad=0) const;
    Element control(int, Axis, int height, Color, bool enabled=true, int pad=12);
    void button(int, SV, Axis, int height=32, bool enabled=true);
    void bar();
    void inspector();
    void statistics();
    void graphHeader();
    void graph();
    void legend();
    void overview();
    void scrolling(int, Element, auto body);
    void paint(bool worldOnly);
    void plot(SDL_Rect);
    void thumb(int);

    void run(const Action&);
    void activate(int);
    void reveal(int);
    void setWidth(int);
    void panZoom(int, Clay_Vector2);
    void key(SDL_Keycode, bool pressed, bool shift);
    void mouse(Uint32 type, Clay_Vector2);
    void refresh();
};
}
