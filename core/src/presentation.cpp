#include "simant/presentation.hpp"
#include "simant/life_tiles.hpp"

#include <string>

namespace simant {

void effect(const Game& g, std::string_view callee, std::initializer_list<EffectArg> args) {
    if (g.effects) g.effects->call(callee, args);
}

std::int64_t reply(const Game& g, std::string_view callee) {
    if (g.effects) {
        auto result = g.effects->call(callee, {}).result;
        if (result) return *result;
    }
    throw Fault("missing reply for " + std::string(callee));
}

// recon: ExchangeLives, EatMyFood (src/simulation/life_tiles.c)
void wait_for_sound(const Game& g) {
    // The local DOS mySoundIsDone always returns 1. An external call can block.
    if (g.effects)
        while (!i16::wrap(reply(g, "mySoundIsDone"))) effect(g, "myDelay", {5});
}

// recon: EditMessage (src/ui/ribbon_messages.c)
void edit_message(Game& g, u32 token, i32 duration, i16 mode, i32 edit_tick, i32 map_tick) {
    auto& view = g.view;
    constexpr i32 indefinite{0x7fffffff};
    // OptionStates[4] belongs to AdviceFeedbackEnabled.
    if (mode == 0 && (!g.controls.messages || view.edit_message)) {
        if (token || view.edit_deadline != indefinite) return;
    }
    view.edit_deadline = duration >= 0 ? edit_tick + duration * 3 / 2 : indefinite;
    if (token != view.edit_message) {
        view.edit_message = token;
        view.edit_dirty = 1;
    }
    view.map_deadline = duration >= 0 ? map_tick + duration * 3 / 2 : indefinite;
    if (token != u32(view.map_message)) {
        view.map_message = token;
        view.map_pending = 1;
    }
}

// recon: SetDefaultWindPrompt (src/ui/scenario_dialogs.c)
void set_default_prompt(Game& g) {
    if (g.effects) return effect(g, "SetDefaultWindPrompt", {1});
    if (!g.clocks.paused)
        edit_message(g, 0, -2, 1, 0, 0);
    else if (g.controls.tool == game_tool::normal)
        edit_message(g, message_token(g.view.prompts, 2), -2, 1, 0, 0);
    else if (g.controls.tool == game_tool::life_transfer)
        edit_message(g, message_token(g.view.prompts, 3), -2, 1, 0, 0);
    else if (g.controls.tool == game_tool::spider_target)
        edit_message(g, message_token(g.view.prompts, 17), -2, 1, 0, 0);
}

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
void pause_game(Game& g, i16 value) {
    if (g.effects) return effect(g, "PauseGame", {value});
    if (!value) {
        if (g.controls.tool == game_tool::life_transfer)
            end_life_transfer_mode(g);
        else if (g.controls.tool == game_tool::spider_target)
            end_target_mode(g);
    }
    g.clocks.paused = value;
    set_default_prompt(g);
    // clip_SetWin, win_SetObjSelectedState, clip_Off, SetMenuEntries.
}

// recon: YellowDialog (src/ui/yellow_commands.c)
void eating_dialog(const Game& g) {
    if (g.effects) return effect(g, "YellowDialog", {9110, -1});
    if (g.controls.picture_dialogs)
        throw Fault("YellowDialog: eating needs modal event and redraw admissions");
}

// recon: DrawCurBalloons (src/ui/edit_view.c)
// Access the null-terminated list supplied by LoadStringAnt, including its sentinel.
u32 message_token(const MessageList& list, i16 index) {
    if (!list.first) throw Fault("missing message list");
    if (index < 0 || index > list.length) throw Fault("message index outside list");
    if (index == list.length) return 0;
    return list.first + index;
}

namespace {

// recon: edit_render_viewport (src/ui/edit_view.c)
// A software TickCount input is consumed only when its call is reached.
i32 next_tick(EditInput& input) {
    if (input.ticks.empty()) throw Fault("Edit redraw: missing TickCount input");
    const i32 now = input.ticks.front();
    input.ticks = input.ticks.subspan(1);
    return now;
}

// recon: BalloonIsVisible (src/ui/edit_view.c)
bool visible(const View& view, i16 plane, i16 x, i16 y) {
    if (plane != view.plane) return false;
    if (x < view.origin[0] || x >= view.origin[0] + view.columns) return false;
    if (y - 3 < view.origin[1] || y >= view.origin[1] + view.rows) return false;
    return true;
}

// recon: AddMsgBalloon (src/ui/edit_view.c)
void enqueue(View& view, i16 x, i16 y, i16 plane, i16 style, u32 token) {
    auto& q = view.balloons;
    const i16 tx = style == 10 ? x / view.tile_width : x;
    const i16 ty = style == 10 ? y / view.tile_height : y;
    if (q.count >= 6 || !visible(view, plane, tx, ty)) return;
    q.points[q.count][0] = style == 10 ? x : view.tile_width * x + 8;
    q.points[q.count][1] = style == 10 ? y : view.tile_height * y + 8;
    q.planes[q.count] = plane;
    q.styles[q.count] = style;
    q.tokens[q.count] = token;
    q.count++;
}

// recon: PreDrawBalloons (src/ui/edit_view.c)
// recon: DrawCurBalloons (src/ui/edit_view.c)
void ant_speech(Game& g, EditInput& input) {
    if (!g.controls.silly || g.view.scent_layer != -1) return;
    auto& b = g.view.balloons;
    auto adopt = [](SpeechTarget& target) {
        if (target.count || target.pending[0] < 0 || target.pending[1] < 0) return false;
        target.current = target.pending;
        target.plane = target.pending_plane;
        target.count++;
        return true;
    };
    auto roll = [&](SpeechChannel& c, i16 delay, auto jitter, auto chance) {
        if (c.deadline < next_tick(input)) {
            const i32 now = next_tick(input);
            c.deadline = now + (g.sim.*jitter)() + delay;
            if ((g.sim.*chance)() == 0) {
                c.want = 1;
                if (!message_token(c.messages, ++c.index)) c.index = 0;
            } else
                c.want = 0;
        }
    };
    auto queue = [&](const SpeechTarget& t, const SpeechChannel& c, i16 style) {
        if (c.want)
            enqueue(g.view, t.current[0], t.current[1], t.plane, style,
                    message_token(c.messages, c.index));
    };
    if (adopt(b.fight)) {
        b.red.deadline = 0;
        b.black.deadline = 0;
    }
    if (b.fight.count > 0) {
        if (!g.clocks.paused) {
            roll(b.black, 60, &SimRng::rand32, &SimRng::rand2);
            roll(b.red, 60, &SimRng::rand32, &SimRng::rand2);
        }
        queue(b.fight, b.black, 0);
        queue(b.fight, b.red, 1);
    }
    auto single = [&](SpeechTarget& t, SpeechChannel& c, i16 delay, auto jitter, auto chance) {
        if (adopt(t)) {
            c.deadline = 0;
            c.want = 0;
        }
        if (t.count > 0) {
            if (!g.clocks.paused) roll(c, delay, jitter, chance);
            queue(t, c, 2);
        }
    };
    single(b.egg, b.eggs, 170, &SimRng::rand32, &SimRng::rand4);
    single(b.queen, b.queens, 180, &SimRng::rand32, &SimRng::rand4);
    single(b.rest, b.resting, 120, &SimRng::rand64, &SimRng::rand2);
}

// recon: PreDrawSpider (src/ui/edit_view.c)
bool spider_visible(const Game& g) {
    const auto& v = g.view;
    const auto& spider = g.creatures.spider;
    if (!spider.enabled) return false;
    i16 px = v.origin[0] * v.tile_width;
    i16 py = v.origin[1] * v.tile_height;
    i16 sx = spider.x;
    i16 sy = spider.y;
    if (v.display_mode == 2) {
        sx = sx * 3 / 4;
        sy = sy * 3 / 4;
    }
    if (v.plane != 1) return false;
    if (px > sx || v.columns * v.tile_width + px < sx) return false;
    if (py > sy || v.rows * v.tile_height + py < sy) return false;
    return spider.x / 16 - v.origin[0] - 3 != 500;
}

// recon: DrawSpider (src/ui/edit_view.c)
// recon: DrawPalps (src/ui/edit_view.c)
void spider_speech(Game& g, EditInput& input) {
    const auto& spider = g.creatures.spider;
    auto& b = g.view.balloons;
    auto& c = b.spider;
    if (spider.mode != 5 && !(spider.mode <= 1 && spider.command < 6))
        g.sim.below(4); // palp variant, pixels only
    if (!g.controls.silly) return;
    if (!g.clocks.paused && c.deadline < next_tick(input)) {
        const i32 now = next_tick(input);
        c.deadline = now + g.sim.rand64() + 180;
        if (g.sim.rand2() == 0) {
            c.want = 1;
            if (++c.index >= 5) c.index = 0;
        } else
            c.want = 0;
    }
    if (spider.mode == b.last_spider_mode && spider.mode <= 4) {
        if (c.want)
            enqueue(g.view, (g.tables.dx[spider.direction] << 3) + spider.x,
                    (g.tables.dy[spider.direction] << 3) + spider.y, 1, 10,
                    message_token(c.messages, spider.mode * 5 + c.index));
    } else {
        const i32 now = next_tick(input);
        c.deadline = now + g.sim.rand32() + 30;
        c.want = 0;
        b.last_spider_mode = spider.mode;
    }
}

}  // namespace

// recon: DoEditUpdateDraw (src/ui/edit_view.c)
// recon: edit_render_viewport (src/ui/edit_view.c)
// recon: DrawBalloons (src/ui/edit_view.c)
void edit_update_draw(Game& g, EditInput& input) {
    if (g.effects) return effect(g, "DoEditUpdateDraw");
    if (!input.open) return;
    auto& view = g.view;
    if (view.edit_message && next_tick(input) > view.edit_deadline) {
        view.edit_dirty = 1;
        view.edit_message = 0;
    }
    const bool spider = spider_visible(g);
    ant_speech(g, input);
    if (spider) spider_speech(g, input);
    // DrawBalloons consumes the producer-valid queue, leaving its slot contents.
    // A hidden prefix can make the original index its one-element handle array
    // past the end. See game-model/fields.json, render_review/DrawBalloons.
    for (i16 i = 0; i < view.balloons.count; ++i) {
        const auto& q = view.balloons;
        if (!q.tokens[i]) break;
        if (!visible(view, q.planes[i], q.points[i][0] / view.tile_width,
                     q.points[i][1] / view.tile_height))
            continue;
        if (i != 0) throw Fault("DrawBalloons: stale queue reaches out-of-range handle slot");
        break;
    }
    view.balloons.count = 0;
    view.edit_dirty = 0;
}

// recon: EggBalloons (src/ui/edit_view.c)
// recon: FightBalloons (src/ui/edit_view.c)
// recon: QueenBalloons (src/ui/edit_view.c)
// recon: RestBalloons (src/ui/edit_view.c)
void report_balloon(const View& view, SpeechTarget& target, i16 x, i16 y, i16 plane) {
    if (target.count || !visible(view, plane, x, y)) return;
    if (target.current[0] == x && target.current[1] == y && target.plane == plane) {
        target.count++;
        return;
    }
    target.pending[0] = x;
    target.pending[1] = y;
    target.pending_plane = plane;
}

}  // namespace simant
