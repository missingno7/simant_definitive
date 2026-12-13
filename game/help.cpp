#include "play.hpp"
#include "simant/catalogue.hpp"

#include <algorithm>

namespace play {
using namespace simant;

int guide_topic(Panel p) {
    switch (p) {
    case Panel::closed: case Panel::guide: return 128;
    case Panel::colony: return 146;
    case Panel::records: return 162;
    case Panel::messages: return 148;
    case Panel::property: return 176;
    case Panel::lessons: return 171;
    case Panel::pause: case Panel::settings: return 174;
    case Panel::credits: case Panel::load: return 0;
    }
    throw Fault("Unclassified Guide panel");
}

int guide_topic(const Command& c) {
    // Match the catalogue's fixed selectors. The DOS cards cover subjects,
    // not every operation (in particular, file and window management).
    const auto commands=command_catalogue();
    const auto match=std::ranges::find_if(commands,[&](const auto& m) {
        return m.command.kind==c.kind && (c.kind!=K::open_view || m.command.window==c.window);
    });
    if (match!=commands.end()) {
        const auto group=match->purpose();
        if (group=="experiment") return 178;
        if (group=="yard") return 176;
        if (group=="behavior") return 146;
        if (group=="caste") return 139;
        if (group=="history") return 162;
        if (group=="info") return 128;
    }
    switch (c.kind) {
    case K::open_view:
        if (c.window==Window::behavior) return 146;
        if (c.window==Window::caste) return 139;
        if (c.window==Window::history) return 162;
        if (c.window==Window::info) return 128;
        return 171;
    case K::new_game: case K::score: return 172;
    case K::population: case K::colony_health_warning: return 162;
    case K::yard_mode: case K::return_patch: case K::queen_drop_or_lift:
    case K::queen_become_worker: return 176;
    case K::plane: return c.value>1 ? 147 : 171;
    case K::focus_red_queen: case K::focus_black_queen: return 145;
    case K::dig: return 147;
    case K::pick_up: case K::drop: case K::health_warning: return 173;
    case K::request_food: return 163;
    case K::attack: case K::recruit: case K::release: return 175;
    case K::alarm_toggle: case K::edit_scent: case K::map_mode: return 149;
    case K::exchange: case K::exchange_begin_or_cancel: return 139;
    case K::focus_player: case K::center: case K::walk: case K::interact:
    case K::switch_primary: case K::center_tile: case K::minimap: return 171;
    case K::pause: case K::speed: case K::stop: case K::scroll: case K::help: return 174;
    case K::option_toggle: return c.value==5 ? 148 : 0;
    case K::spider_walk: case K::spider_target_begin_or_cancel: case K::spider_target:
    case K::spider_hunt_toggle: case K::spider_laser_toggle: case K::focus_spider:
    case K::cancel_new_game: case K::load: case K::save: case K::about:
    case K::dialog_choose: case K::dialog_save_decision: case K::dialog_continue:
    case K::end_game_continue: case K::cancel_popup: case K::map_traces_toggle:
    case K::window_move: case K::window_resize: case K::window_zoom: case K::window_close:
    case K::window_lower: case K::window_focus_step: case K::window_focus_or_dismiss:
    case K::cheat: return 0;
    default: throw Fault("Unclassified Guide command");
    }
}

int guide_topic(const scene::Actor& a) {
    if (a.species!=scene::Species::ant) return 0;
    using C=scene::Caste;
    switch (a.caste) {
    case C::worker: return 140;
    case C::soldier: return 141;
    case C::replete: return 142;
    case C::male: return 143;
    case C::new_queen: return 144;
    case C::queen: return 145;
    case C::brood: return 164;
    case C::fight: return 150;
    default: return 135;
    }
}

namespace {
int topic_at(const Game& g,const View& v,const Layout& l,int x,int y) {
    const auto& items=l.viewport.contains(x,y) ? l.body : l.items;
    for (auto i=items.rbegin();i!=items.rend();++i) {
        if (!i->box.contains(x,y)) continue;
        if (i->topic) return *i->topic;
        if (auto* c=std::get_if<Command>(&i->action)) return guide_topic(*c);
        if (auto* p=std::get_if<Panel>(&i->action)) return guide_topic(*p);
        if (auto* s=std::get_if<Select>(&i->action)) {
            if (s->kind==Select::article && s->value) return s->value;
            if (s->kind==Select::definition && s->value) return -s->value;
            if (s->kind==Select::show || s->kind==Select::message) return 148;
            if (s->kind==Select::scent) return 149;
            if (s->kind==Select::locate) return 147;
        }
        if (auto* a=std::get_if<Local>(&i->action); a && *a!=Local::none) {
            if (*a==Local::choose_scent) return 149;
            if (*a==Local::find || *a==Local::fold_map || *a==Local::fold_previews) return 171;
            return 0;
        }
        if (std::holds_alternative<FileAction>(i->action)) return 0;
    }
    if (l.dock.contains(x,y)) return guide_topic(l.yard && v.panel==Panel::closed ? Panel::property : v.panel);
    if (l.title) return 0;
    if (l.top.contains(x,y)) return 172;
    if (l.strip.contains(x,y)) return tools(g).experimental ? 178 : 171;
    if (l.inspection.contains(x,y) || l.variants.contains(x,y)) return 178;
    if (l.overview.contains(x,y)) return 171;
    if (l.yard) return 176;
    if (!l.world.contains(x,y)) return 0;
    const auto col=i16::wrap((x-l.left)/(16*l.zoom)), row=i16::wrap((y-l.top_pixel)/(16*l.zoom));
    const auto plane=logical_view(g).plane;
    const auto p=player_status(g);
    if (p.plane==plane && p.x==col && p.y==row && p.control!=PlayerStatus::Control::experimental)
        return guide_topic(p.body);
    const auto cell=inspect_cell(g,plane,col,row);
    if (cell.occupant) return guide_topic(*cell.occupant);
    if (cell.creature) return guide_topic(*cell.creature);
    if (cell.ground.food) return 173;
    if (cell.passage || plane>1 || cell.ground.dirt) return 147;
    if (cell.ground.pebble || cell.ground.wall) return 175;
    return l.scent ? 149 : 0;
}
}

void toggle_help(View& v) {
    v.help=!v.help;
    v.help_message.clear();
}

void explain(Session& session,View& v,const Layout& l,int x,int y) {
    const int topic=topic_at(session.game(),v,l,x,y);
    v.help=false;
    v.help_message.clear();
    if (topic<0) {
        v.definition=-topic;
        return;
    }
    if (!topic || !session.cards().contains(i16::wrap(topic))) {
        v.help_message="No Guide entry for this selection.";
        return;
    }
    v.chooser=Local::none;
    apply_action(session,v,l,Select{Select::article,topic});
}
} // namespace play
