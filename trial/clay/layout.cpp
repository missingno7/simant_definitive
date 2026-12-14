#include "screen.hpp"
#include <algorithm>

namespace ui {
constexpr auto grow = CLAY_SIZING_GROW();
constexpr auto fit = CLAY_SIZING_FIT();
constexpr Clay_ChildAlignment center{CLAY_ALIGN_X_CENTER,CLAY_ALIGN_Y_CENTER};
static void space() { CLAY({.layout={.sizing={grow,grow}}}) {} }

void Screen::text(SV s, int size, Color color, bool bold, bool wrap) {
    auto& owned = strings.emplace_back(s);
    Clay_String str{false,int(owned.size()),owned.data()};
    CLAY_TEXT(str, CLAY_TEXT_CONFIG({.textColor=color, .fontId=uint16_t(bold), .fontSize=px(size),
        .wrapMode=wrap ? CLAY_TEXT_WRAP_WORDS : CLAY_TEXT_WRAP_NONE}));
}

Element Screen::row(int height, int gap, int pad) const {
    return {.layout={.sizing={grow,height ? fixed(height) : fit},
        .padding={px(pad),px(pad),0,0}, .childGap=px(gap), .childAlignment={.y=CLAY_ALIGN_Y_CENTER}}};
}
Element Screen::column(Axis width, Axis height, int gap, int pad) const {
    return {.layout={.sizing={width,height}, .padding=CLAY_PADDING_ALL(px(pad)),
        .childGap=px(gap), .layoutDirection=CLAY_TOP_TO_BOTTOM}};
}

Element Screen::control(int c, Axis width, int height, Color fill, bool enabled, int pad) {
    tabs.push_back(c);
    auto e=row(height,8,pad);
    e.id=id(c);
    e.layout.sizing.width=width;
    e.layout.childAlignment=center;
    bool pressed=(hot==c && down==c) || keyDown==c;
    e.backgroundColor=enabled ? (pressed ? active : hot==c ? hover : fill) :
        (hot==c ? line : dark);
    e.cornerRadius=CLAY_CORNER_RADIUS(float(px(4)));
    if (keyboard && focus==c) e.border={gold,CLAY_BORDER_OUTSIDE(px(2))};
    else if (!enabled || pressed) e.border={enabled ? accent : line,CLAY_BORDER_OUTSIDE(px(1))};
    return e;
}
void Screen::button(int c, SV s, Axis width, int height, bool enabled) {
    CLAY(control(c,width,height,enabled && c>=attack ? active : lift,enabled,8)) {
        text(s,14,enabled ? (c>=attack ? accent : ink) : dim,true);
    }
}

void Screen::scrolling(int c, Element box, auto body) {
    box.id=id(c);
    box.clip={.vertical=true,.childOffset=offsets[c-events]};
    CLAY(box) { body(); }
}

void Screen::bar() {
    auto e=row(roomy()?64:52,12,16);
    e.backgroundColor=dark;
    CLAY(e) {
        if (d.width-side>=px(640)) {
            text(tr(L::title),20,accent,true);
            text(tr(manual ? view.plane : game.pinned() ? game.pinned()->last.cell.plane : Plane::surface),15,ink);
        }
        space();
        text(tr(L::step),14,muted);
        text(std::to_string(game.step()),15,ink,true);
        if (d.width-side>=px(472)) {
            button(zoomOut,tr(L::zoom_out),fit);
            button(zoomIn,tr(L::zoom_in),fit);
        }
        button(reset,tr(L::reset),fit);
    }
}

void Screen::inspector() {
    auto rail=control(edge,fixed(8),0,dark,true,0);
    rail.layout.sizing.height=grow;
    CLAY(rail) {
        CLAY({.layout={.sizing={fixed(4),fixed(48)}},.backgroundColor=down==edge ? accent : muted,
            .cornerRadius=CLAY_CORNER_RADIUS(float(px(2)))}) {}
    }
    int pad=roomy()?24:16;
    auto page=column(CLAY_SIZING_FIXED(float(side-px(8))),grow);
    page.backgroundColor=panel;
    CLAY(page) {
        auto header=row(roomy()?64:52,8,pad);
        header.backgroundColor=dark;
        CLAY(header) {
            text(tr(L::inspector),20,ink,true);
            if (game.pinned()) {
                text(data.identity,18,accent,true);
                space();
                button(unpin,tr(L::unpin),fit);
            }
        }
        auto contents=column(grow,grow,roomy()?16:8,pad);
        auto body=[&] {
            if (!game.pinned()) {
                text(tr(L::select_hint),15,muted,false,true);
                return;
            }
            if (!data.lost.empty()) {
                auto banner=row(36,8,12);
                banner.backgroundColor={72,48,46,255};
                CLAY(banner) {
                    text(tr(L::gone),15,coral,true);
                    space();
                    text(tr(L::cause),14,ink);
                    text(data.lost,14,ink,true);
                }
            }
            CLAY(column(grow,fit)) {
                for (auto& f : data.fields) {
                    CLAY(row(roomy()?32:24)) {
                        text(f.title,roomy()?16:14,muted);
                        space();
                        text(f.value,roomy()?16:14,ink,true);
                    }
                }
            }
            auto group=column(grow,fit,roomy()?8:4);
            group.border={line,{.top=px(1)}};
            group.layout.padding.top=px(roomy()?16:8);
            CLAY(group) {
                text(tr(L::commands),17,ink,true);
                int i=0;
                for (auto& o : data.orders) {
                    CLAY(row(0,12)) {
                        button(attack+i++,o.title,fixed(tr.long_text ? 152 : 132),roomy()?40:32,o.enabled);
                        CLAY(column(grow,fit)) {
                            text(o.reason,roomy()?14:13,o.enabled ? accent : muted,false,true);
                        }
                    }
                }
            }
            CLAY(row(28)) {
                text(tr(L::transitions),17,ink,true);
                space();
                text(std::to_string(data.events.size()),14,muted,true);
            }
            int rows=d.height>=px(800) ? 8 : data.lost.empty() ? 6 : 5;
            auto list=column(grow,small() ? fit : CLAY_SIZING_GROW(0,float(px(rows*(roomy()?36:28)))));
            list.backgroundColor=dark;
            auto records=[&] {
                int i=0;
                for (auto& record : data.events) {
                    auto r=row(roomy()?36:28,12,12);
                    r.layout.padding.right=px(20);
                    if (i++%2) r.backgroundColor={29,42,49,255};
                    CLAY(r) {
                        text(record.step,13,muted);
                        text(record.change,14,ink);
                        space();
                        text(record.cell,14,muted);
                    }
                }
            };
            tabs.push_back(events);
            if (focus==events && keyboard) list.border={gold,CLAY_BORDER_OUTSIDE(px(2))};
            if (small()) {
                list.id=id(events);
                CLAY(list) { records(); }
            } else scrolling(events,list,records);
        };
        if (small()) scrolling(details,contents,body);
        else CLAY(contents) { body(); }
    }
}

void Screen::graphHeader() {
    constexpr L ranges[]{L::all,L::last32,L::last16};
    CLAY(row(36)) {
        auto heading=control(toggle,fit,36,panel,true,d.width-side<px(400)?4:8);
        CLAY(heading) {
            text(tr(L::statistics),18,ink,true);
            text(expanded ? "−" : "+",18,accent,true);
        }
        space();
        if (expanded) {
            if (d.width-side>=px(456) && (narrow() || d.width-side>=px(924))) text(tr(L::range),14,muted);
            CLAY(control(range,fit,32,lift,true,8)) {
                text(tr(ranges[span]),14,ink,true);
                text("›",16,accent,true);
            }
        }
    }
}

void Screen::graph() {
    auto graphBox=column(grow,grow,0,8);
    graphBox.backgroundColor=dark;
    CLAY(graphBox) {
        CLAY({.layout={.sizing={grow,grow},.childGap=px(8)}}) {
            auto axis=column(fixed(36),grow);
            axis.layout.childAlignment.x=CLAY_ALIGN_X_RIGHT;
            CLAY(axis) {
                for (int j=4;j>=0;--j) {
                    CLAY(row(20,0)) {
                        space();
                        text(std::to_string(data.ceiling*j/4),13,muted);
                    }
                    if (j) space();
                }
            }
            auto plotArea=column(grow,grow);
            plotArea.layout.padding={0,px(16),px(10),px(10)};
            CLAY(plotArea) {
                CLAY({.layout={.sizing={grow,grow}},.custom={.customData=&data}}) {}
            }
        }
        auto ticks=row(20,0);
        ticks.layout.padding.left=px(28);
        CLAY(ticks) {
            if (data.points.size()>1) {
                int last=int(data.points.size())-1;
                for (int i=0;i<=4;++i) {
                    if (i) space();
                    auto tick=column(fixed(32),fit);
                    tick.layout.childAlignment.x=CLAY_ALIGN_X_CENTER;
                    CLAY(tick) { text(std::to_string(data.first+1+(last*i+2)/4),13,muted); }
                }
            }
        }
    }
}

void Screen::legend() {
    CLAY(row(36,0,8)) { text(tr(L::series),16,ink,true); }
    CLAY(column(grow,fit,roomy()?4:2)) {
        for (auto key : series) {
            int i=int(key);
            auto option=control(series0+i,grow,roomy()?30:22,shown[i] ? line : panel,true,8);
            option.layout.childAlignment.x=CLAY_ALIGN_X_LEFT;
            CLAY(option) {
                auto mark=column(fixed(12),fixed(12));
                mark.cornerRadius=CLAY_CORNER_RADIUS(float(px(2)));
                if (shown[i]) mark.backgroundColor=colors[i];
                else mark.border={dim,CLAY_BORDER_OUTSIDE(px(1))};
                CLAY(mark) {}
                text(tr(key),roomy()?15:14,shown[i] ? ink : muted,shown[i]);
            }
        }
    }
}

void Screen::overview() {
    int num=tr.long_text ? (roomy()?84:76) : 56;
    auto valueCell=[&](SV s,Color color,bool bold) {
        auto cell=column(fixed(num),fit);
        cell.layout.childAlignment.x=CLAY_ALIGN_X_RIGHT;
        CLAY(cell) { text(s,roomy()?15:14,color,bold); }
    };
    CLAY(row(36,0,4)) {
        text(tr(L::overview),16,ink,true);
        space();
        valueCell(tr(Side::black),accent,true);
        valueCell(tr(Side::red),coral,true);
    }
    CLAY(column(grow,fit)) {
        int i=0;
        for (auto& r : data.table) {
            bool principal=i==0 || i==6 || i>=10;
            auto band=row(roomy()?28:20,0,4);
            if (principal) band.backgroundColor=line;
            else band.layout.padding.left=px(16);
            CLAY(band) {
                text(r.title,roomy()?15:14,principal?ink:muted,principal);
                space();
                valueCell(std::to_string(r.black),ink,principal);
                valueCell(std::to_string(r.red),ink,principal);
            }
            ++i;
        }
    }
}

void Screen::statistics() {
    int body=roomy()?336:240;
    int pad=roomy()?20:12;
    auto deck=row(0,pad,pad);
    deck.backgroundColor=panel;
    deck.layout.padding.top=deck.layout.padding.bottom=px(pad);
    deck.layout.childAlignment.y=CLAY_ALIGN_Y_TOP;
    if (!expanded) CLAY(deck) { graphHeader(); }
    else if (!narrow() && !small()) {
        deck.layout.sizing.height=fixed(body+44+2*pad);
        CLAY(deck) {
            CLAY(column(grow,grow,8)) { graphHeader(); graph(); }
            CLAY(column(fixed(roomy()?224:196),fit,8)) { legend(); }
            CLAY(column(fixed(tr.long_text ? (roomy()?324:300) : (roomy()?312:264)),fit,8)) {
                overview();
            }
        }
    } else {
        deck.layout.layoutDirection=CLAY_TOP_TO_BOTTOM;
        deck.layout.sizing.height=CLAY_SIZING_FIXED(float(std::min(d.height*2/3,int(px(428)))));
        CLAY(deck) {
            graphHeader();
            auto scroll=column(grow,grow,12);
            scroll.layout.padding.right=px(12);
            scrolling(stats,scroll,[&] {
                if (d.width-side>=px(556)) {
                    CLAY(row(roomy()?380:284,12)) {
                        CLAY(column(grow,grow)) { graph(); }
                        CLAY(column(fixed(roomy()?224:196),fit,8)) { legend(); }
                    }
                } else {
                    CLAY(column(grow,fit,8)) { legend(); }
                    CLAY(column(grow,fixed(232))) { graph(); }
                }
                CLAY(column(grow,fit,8)) { overview(); }
            });
        }
    }
}

void Screen::layout() {
    strings.clear();
    tabs.clear();
    for (int c : {events,details,stats}) {
        auto s=Clay_GetScrollContainerData(id(c));
        offsets[c-events]=s.found ? *s.scrollPosition : Clay_Vector2{};
    }
    Clay_BeginLayout();
    CLAY({.layout={.sizing={grow,grow}},.backgroundColor=dark}) {
        CLAY(column(grow,grow)) {
            bar();
            CLAY({.id=id(world),.layout={.sizing={grow,grow}},.image={.imageData=&view}}) {}
            statistics();
        }
        inspector();
        if (showTip && hot>=attack && hot<events && game.pinned()) {
            auto b=bounds(hot);
            auto tip=column(fixed(248),fit,4,12);
            tip.floating={.offset={b.x-float(px(12)),std::clamp(b.y+b.height/2,float(px(64)),float(d.height-px(64)))},
                .zIndex=2,.attachPoints={CLAY_ATTACH_POINT_RIGHT_CENTER,CLAY_ATTACH_POINT_LEFT_TOP},
                .pointerCaptureMode=CLAY_POINTER_CAPTURE_MODE_PASSTHROUGH,.attachTo=CLAY_ATTACH_TO_ROOT};
            tip.backgroundColor=dark;
            tip.border={muted,CLAY_BORDER_OUTSIDE(px(1))};
            tip.cornerRadius=CLAY_CORNER_RADIUS(float(px(4)));
            auto& o=data.orders[hot-attack];
            CLAY(tip) {
                text(o.tip,14,ink,true,true);
                text(o.reason,14,o.enabled?accent:gold,false,true);
            }
        }
    }
    commands=Clay_EndLayout();
    // Range is visually next to the plot, but follows all series in keyboard order.
    if (expanded) std::rotate(std::ranges::find(tabs,range),std::ranges::find(tabs,series0),
                              std::ranges::find(tabs,series0+9)+1);
    auto r=pixels(bounds(world));
    if (!manual) view=camera(game,r.w,r.h,d.scale);
    else { view.width=r.w; view.height=r.h; }
}
}
