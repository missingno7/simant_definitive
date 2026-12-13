#include "builder.hpp"

#include <algorithm>

namespace play {
using namespace simant;
namespace {
const char* chapter(int n) {
    return n<=9 ? "Your ant" : n<=23 ? "Food" : n<=31 ? "Followers" :
           n<=38 ? "The yard" : n<=50 ? "The colony" : "The raid";
}

// GiveLesson supplies the text and LessonDone owns progression. Replace
// references to historical gestures and controls with this screen's actions.
std::string text(const Lesson& card) {
    switch (card.number.raw()) {
    case 3: return "Click the brown dirt near your yellow ant to dig a tunnel. Dig at least three new cells and let your ant stop.";
    case 4: return "Good! Try digging a little farther. Dig at least eleven more cells and let your ant stop.";
    case 5: return "Dig to the blue edge at the top of the nest to reach the surface.";
    case 8: case 50: return "Use Home to bring your ant back to the middle of the view.";
    case 9: return "Use the arrow keys to scroll the world.";
    case 10: return "Time to find food for the colony. Open the map and look for the green dots.";
    case 12: return "Find the nearest food on the map. Return to the close-up view to set off.";
    case 13: return "Walk onto a piece of food. Point at it and press W.";
    case 14: return "You are hungry. Point at a piece of food and choose Eat to restore your health above 90.";
    case 16: return "Bring food back to the colony. Pick up another piece of food.";
    case 17: return "You picked up the food instead of eating it. Your ant eats when its health is low. Check the health bar below.";
    case 19: return "Point inside the tunnel and press Space to drop the food.";
    case 21: return "Find a pebble on the surface and pick it up.";
    case 22: return "Walk somewhere else and press Space to drop the pebble.";
    case 24: return "Recruit at least two followers. Choose +10 to call nearby black ants.";
    case 27: return "Turn on Alarm and walk a few steps. Wait for your ant to finish laying a trail.";
    case 28: return "Alarm scent calls your ants to defend the area. Turn Alarm off again.";
    case 30: return "Choose Exchange and click a nearby black ant to take control of it.";
    case 32: case 42: return "Open the map again to see the whole patch.";
    case 33: return "Open the Yard to see where your patch is on the property.";
    case 34: return "The blue outline marks the patch where your colony lives.";
    case 36: return "Choose House to look inside.";
    case 38: return "Return to the Surface view of your patch.";
    case 39: return "Open Behavior to see how the black ants divide their work.";
    case 40: return "The Behavior triangle sets the balance between foraging, digging and caring for the nest.";
    case 41: return "Drag the gold dot in the Behavior triangle to change the share of ants nursing the brood.";
    case 43: return "Open map help to learn the controls.";
    case 44: return "Use What is this? in the Guide to learn about a control or an object in the world.";
    case 45: return "Compare the red and black populations in the colony summary below.";
    case 46: return "Inspect the population to see a breakdown of the two colonies.";
    case 47: return "Open Caste to see the types of ants your queen produces.";
    case 48: return "Use the Caste triangle to set the balance of workers, soldiers and breeders.";
    case 49: return "Return to the close-up view of your patch.";
    case 52: return "Recruit more than 40 followers for the raid. Try +10 several times or call them all.";
    case 56: return "You have reached the last lesson. Open the Guide for more strategies and keep exploring!";
    default: return card.content.text;
    }
}

struct Task {
    std::string label{};
    Command command{};
};
Task task(LessonGoal goal) {
    using G=LessonGoal;
    switch (goal) {
    case G::focus_map: return {"Open map",{K::open_view,0,0,Window::map}};
    case G::focus_local: return {"Close-up",{K::open_view,0,0,Window::edit}};
    case G::center_player: return {"Find my ant",{K::focus_player}};
    case G::map_help: return {"Map help",{K::help,0,0,Window::map}};
    case G::inspect_population: return {"Population",{K::population}};
    case G::view_yard: return {"View yard",{K::yard_mode}};
    case G::view_house: return {"View house",{K::yard_mode,1}};
    case G::view_surface: return {"Surface",{K::plane,1}};
    case G::focus_behavior: return {"Behavior",{K::open_view,0,0,Window::behavior}};
    case G::focus_caste: return {"Caste",{K::open_view,0,0,Window::caste}};
    default: return {};
    }
}
}

void Builder::tutorial_dock() {
    const auto bar=out.lesson_bar;
    box(bar,rgb(0x19232a),rgb(0x385363)).topic=171;
    const auto active=tutorial(g);
    const int n=out.lesson;
    const int x=bar.x+px(18), right=bar.right()-px(272);
    const int done=n-1;
    const auto title=active ? std::string(chapter(n))+"     Lesson "+std::to_string(n)+" of 56" : "Tutorial complete";
    label({x,bar.y+px(7),px(240),px(23)},title,blue,16,Face::bold,true);
    const int start=x+px(245), step=(bar.right()-start-px(150))/56;
    for (int i=0;i<56;++i)
        box({start+i*step,bar.y+px(15),step-px(2),px(7)},i<done ? blue : i==done ? amber : rule);
    label({start+56*step,bar.y+px(7),px(142),px(23)},std::to_string(done)+" complete",muted);
    const int end=paragraph({x,bar.y+px(34),right-x,0},active ? text(*active) :
        "All 56 lessons complete. Explore the Guide or keep playing.",16);
    if (end>bar.bottom()) throw Fault("Tutorial instruction exceeds the lesson dock");
    button({right+px(10),bar.y+px(39),px(116),px(36)},"All lessons",Panel::lessons,{},view.panel==Panel::lessons);
    const Box action{right+px(134),bar.y+px(39),px(124),px(36)};
    if (!active) button(action,"Strategy",Select{Select::article,171},{},true);
    else {
        const auto next=task(active->goal);
        if (!next.label.empty()) {
            if (!availability(g,next.command).allowed() && (next.command.kind==K::help || next.command.kind==K::population))
                button(action,"Open map",Command{K::open_view,0,0,Window::map},{},true);
            else button(action,next.label,next.command,{},active->given,active->given);
        } else if (active->goal==LessonGoal::change_behavior)
            button(action,"Colony",Panel::colony,{},view.panel==Panel::colony);
        else if (active->goal==LessonGoal::advance) label(action,"Reading",muted);
        else button(action,"Try it now",Local::practice,{},true);
    }
}

int Builder::lesson_page(Box page) {
    const int x=page.x,w=page.w;
    int y=page.y;
    for (int i=1;i<=56;++i) {
        const auto card=tutorial_card(g,i16::wrap(i));
        if (i==1 || std::string_view(chapter(i))!=chapter(i-1)) {
            label({x,y,w,px(32)},chapter(i),blue,17,Face::bold,true);
            y+=px(36);
        }
        const bool current=i==out.lesson;
        const auto index=out.body.size();
        box({x,y,w,0},view.lesson==i ? raised : night,current ? amber : rule,5).action=Select{Select::lesson,i};
        const int end=paragraph({x+px(45),y+px(7),w-px(90),0},text(card),14);
        auto& row=out.body[index].box;
        row.h=end-y+px(7);
        page_rows.push_back(row);
        const int height=row.h;
        label({x,y,px(44),height},std::to_string(i),current ? amber : muted);
        icon({page.right()-px(36),y,px(32),height},i<out.lesson ? Icon::check : current ? Icon::right : Icon::chevron,i<out.lesson ? green : current ? amber : muted);
        y+=height+px(5);
        if (view.lesson==i) {
            if (i==11) {
                // The shipped databases lack picture 17014 (inventory,
                // lesson.11). This lesson describes the actual patch map.
                const int k=std::max(1,w/512);
                auto& map=box({page.cx()-256*k,y,512*k,256*k});
                map.magnification=k;
                session.renderer().draw(map.picture.emplace(512,256).canvas(),
                    scene::map(g,1,{0,0,0,0}),{render::Space::map});
                y+=256*k+px(14);
            } else if (card.illustration.key) {
                const auto id=static_cast<resources::SignedWord>(card.illustration.key.raw());
                const auto& art=std::get<resources::Picture>(session.renderer().ui(2,id)).image;
                const int k=std::max(1,std::min({(w-px(20))/art.width,px(144)/art.height,out.zoom}));
                y+=px(7);
                const Box picture{page.cx()-art.width*k/2,y,art.width*k,art.height*k};
                box(picture.inset(-px(7)),night,rule,5);
                auto& item=box(picture);
                item.magnification=k;
                session.renderer().picture(item.picture.emplace(art.width,art.height).canvas(),0,0,id);
                y+=art.height*k+px(19);
            }
        }
    }
    return y;
}
} // namespace play
