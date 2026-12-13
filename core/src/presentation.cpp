#include "simant/presentation.hpp"
#include "session_view.hpp"
#include "simant/game_commands.hpp"
#include "simant/life_tiles.hpp"
#include "simant/food_water_counts.hpp"
#include "simant/strategy.hpp"
#include "simant/world_generation.hpp"
#include "simant/yard_commands.hpp"
#include "simant/yellow_ant.hpp"

#include <algorithm>
#include <string>

namespace simant {

// Keep the canonical literal (the caller's string_view may be transient).
void trace_audio(Game& g, std::string_view callee, std::initializer_list<EffectArg> args) {
    if (!g.audio_trace) return;
    constexpr std::string_view names[] = {
        "myBeginSound", "myBeginSoundReverse", "myBeginSong", "StopSong",
        "mySongIsDone", "mySoundIsDone", "snd_service_pending", "snd_init_driver_once",
        "snd_start_effect_one_if_music",
        "snd_yellow_ant_hook_noop", "snd_antlion_effect_noop", "snd_cheat_request_noop",
        "TryAntTheme", "MakeBark"
    };
    for (auto name : names) {
        if (callee != name) continue;
        auto& r = g.audio_trace->calls.emplace_back();
        r.api = name;
        r.music = g.controls.music != 0;
        r.effects = g.controls.effects != 0;
        r.tick = g.schedule.clock.tick;
        for (auto arg : args) {
            // stop: invalid
            if (arg.kind != EffectArg::Kind::number) throw Fault("non-numeric audio argument");
            r.args[r.count++] = i32::wrap(arg.value);
        }
        return;
    }
}

// recon: EndGameDialog (src/ui/scenario_dialogs.c)
// recon: DrawSimPayoff (src/ui/intro_credits.c)
void queue_music(Game& g, i16 id) {
    trace_audio(g, "myBeginSong", {id, 0x7e});
    if (g.controls.music) g.audio.push_back({AudioRequest::Kind::queue_music, id, g.schedule.clock.tick});
}

void end_sequence(Game& g) {
    if (g.controls.music) g.audio.push_back({AudioRequest::Kind::end_sequence, 0, g.schedule.clock.tick});
}

// recon: myBeginSound, myBeginSoundReverse, myBeginSong (src/sound/game_interface.c)
void effect(Game& g, std::string_view callee, std::initializer_list<EffectArg> args) {
    // DoAntLions pushes six unused arguments. The vector records the stub's
    // declared parameter list (void), while the session retains the call site.
    // sink: dispatch
    if (g.effects && callee == "snd_antlion_effect_noop") {
        trace_audio(g, callee);
        g.effects->call(callee, {});
        return;
    }
    trace_audio(g, callee, args);
    using Kind = AudioRequest::Kind;
    const auto tick = g.schedule.clock.tick;
    if (callee == "myBeginSound" || callee == "myBeginSoundReverse" || callee == "myBeginSong") {
        // stop: invalid
        if (!args.size() || args.begin()->kind != EffectArg::Kind::number) throw Fault("missing audio ID");
        const auto id = i16::wrap(args.begin()->value);
        if (callee == "myBeginSong") {
            if (g.controls.music) g.audio.push_back({Kind::music, id, tick});
        } else if (g.controls.effects) g.audio.push_back({Kind::effect, id, tick});
    } else if (callee == "StopSong") g.audio.push_back({Kind::stop_music, 0, tick});
    else if (callee == "snd_start_effect_one_if_music" && g.controls.music)
        g.audio.push_back({Kind::effect, 1, tick});
    // sink: dispatch
    if (g.effects) g.effects->call(callee, args);
}

std::int64_t reply(const Game& g, std::string_view callee) {
    return reply(g, callee, {});
}

std::int64_t reply(const Game& g, std::string_view callee, std::initializer_list<EffectArg> args) {
    // sink: dispatch
    if (g.effects) {
        auto result = g.effects->call(callee, args).result;
        if (result) return *result;
    }
    // stop: invalid
    throw Fault("missing reply for " + std::string(callee));
}

// recon: ExchangeLives, EatMyFood (src/simulation/life_tiles.c)
void trace_effect_wait(Game& g) {
    // recon: mySoundIsDone (src/sound/game_interface.c)
    // The original always returns true. Only an isolated vector can
    // supply a retry. Neither path consults a backend.
    for (;;) {
        trace_audio(g, "mySoundIsDone");
        // sink: only myDelay(5) between sound polls. The sound-off schedule completes on the first poll.
        if (!g.effects || i16::wrap(reply(g, "mySoundIsDone"))) return;
        effect(g, "myDelay", {5});
    }
}

// recon: EditMessage (src/ui/ribbon_messages.c)
void edit_message(Game& g, u32 token, i32 duration, i16 mode, i32 edit_tick, i32 map_tick) {
    const i32 ticks[] = {edit_tick, map_tick};
    EditInput input{false, ticks};
    timed_message(g, token, duration, mode, input);
}

// recon: EditMessage (src/ui/ribbon_messages.c)
void timed_message(Game& g, u32 token, i32 duration, i16 mode, EditInput& input,
                   std::optional<Anchor> anchor) {
    auto& view = g.view;
    constexpr i32 indefinite{0x7fffffff};
    // OptionStates[4] belongs to AdviceFeedbackEnabled.
    // effect: rule ribbons-and-colony-redraw
    if (mode == 0 && (!g.controls.messages || view.edit_message)) {
        if (token || view.edit_deadline != indefinite) return;
    }
    view.edit_deadline = duration >= 0 ? next_tick(input) + duration * 3 / 2 : indefinite;
    const bool changed = token != view.edit_message || token != u32(view.map_message);
    if (token != view.edit_message) {
        view.edit_message = token;
        view.edit_dirty = 1;
    }
    view.map_deadline = duration >= 0 ? next_tick(input) + duration * 3 / 2 : indefinite;
    if (token != u32(view.map_message)) {
        view.map_message = token;
        view.map_pending = 1;
    }
    if (changed && token && g.input) post_message(g, token, anchor);
}

// recon: SetDefaultWindPrompt (src/ui/scenario_dialogs.c)
void set_default_prompt(Game& g, i16 mode) {
    // sink: native
    if (g.effects) return effect(g, "SetDefaultWindPrompt", {mode});
    if (!g.clocks.paused)
        edit_message(g, 0, -2, mode, 0, 0);
    else if (g.controls.tool == game_tool::normal)
        edit_message(g, message_token(g.view.prompts, 2), -2, mode, 0, 0);
    else if (g.controls.tool == game_tool::life_transfer)
        edit_message(g, message_token(g.view.prompts, 3), -2, mode, 0, 0);
    else if (g.controls.tool == game_tool::spider_target)
        edit_message(g, message_token(g.view.prompts, 17), -2, mode, 0, 0);
}

// recon: PauseGame (src/ui/game_menu.c)
// recon: SetPause (src/ui/game_menu.c)
void pause_game(Game& g, i16 value) {
    // sink: native
    if (g.effects) return effect(g, "PauseGame", {value});
    if (!value) {
        if (g.controls.tool == game_tool::life_transfer)
            end_life_transfer_mode(g);
        else if (g.controls.tool == game_tool::spider_target)
            end_target_mode(g);
    }
    // effect: rule input-and-controls
    g.clocks.paused = value;
    set_default_prompt(g);
    // clip_SetWin, win_SetObjSelectedState, clip_Off, SetMenuEntries.
}

namespace {

// recon: YellowDialog (src/ui/yellow_commands.c)
void yellow_dialog(Game& g, ActionInput& input, i16 bitmap, i16 prompt) {
    // sink: native
    if (g.effects) return effect(g, "YellowDialog", {bitmap, prompt});
    if (!g.controls.picture_dialogs) return;
    if (!input.edit.clock) return modal_draws(g, input);
    raise_window(g, Window::other);
    auto& clock = *input.edit.clock;
    if (bitmap == 9110) {
        clock.delay(45, &g);
        clock.delay(45, &g);
    } else {
        // myDelay may also stop at the current dialog deadline.
        auto end = clock;
        end.delay(300);
        u16 polls = end.tick - clock.tick;
        if (g.input) polls = g.input->notice(notice_request(g, bitmap, 1010, 23 + prompt, polls));
        if (polls >= end.tick - clock.tick) clock.delay(300, &g);
        else for (u16 i = 0; i < polls; ++i) {
            clock.advance();
            trace_audio(g, "snd_service_pending");
        }
    }
    trace_audio(g, "snd_service_pending");
    // No pending BIOS key, so the optional three-second wait is not entered.
    close_window(g, Window::other);
}

}  // namespace

// recon: EatMyFood (src/simulation/life_tiles.c)
void eating_dialog(Game& g, ActionInput& input) {
    // sink: native
    if (g.effects) return effect(g, "YellowDialog", {9110, -1});
    if (!g.controls.picture_dialogs) return;
    // Isolated function vectors can intercept both waits and win_Close,
    // supplying only Edit admissions. A scheduled pass owns the real waits.
    if (!input.edit.clock && !input.modal_edit_draws.empty()) return modal_draws(g, input);
    auto& edit = input.edit;
    auto& ui = input.eating;
    auto& timer = edit.clock ? *edit.clock : g.schedule.clock;
    bool open = true;
    bool pending = false;
    auto expose = [&] {
        const auto& windows = g.schedule.windows;
        if (!ui.window_draws.empty() && ui.window_draws.size() < windows.size())
            // stop: invalid
            throw Fault("YellowDialog.eating: incomplete exposure admissions");
        for (auto it = windows.rbegin(); it != windows.rend(); ++it) {
            i16 flags = 3;
            if (!ui.window_draws.empty()) {
                flags = ui.window_draws.front();
                ui.window_draws = ui.window_draws.subspan(1);
            }
            window_draw(g, *it, input, flags);
        }
    };
    // win_Events does not dequeue a translated event. A close can redraw
    // synchronously even when the translation reports no pending input.
    auto events = [&] {
        trace_audio(g, "snd_service_pending");
        if (pending || ui.events.empty()) return pending;
        const auto event = ui.events.front();
        ui.events = ui.events.subspan(1);
        // win_dispatch_object_event timestamps the first object click.
        if (event == EatingEvent::inside) next_tick(edit);
        pending = event == EatingEvent::pending || event == EatingEvent::inside ||
                  event == EatingEvent::outside || event == EatingEvent::redraw_pending;
        if (open && (event == EatingEvent::close || event == EatingEvent::outside)) {
            open = false;
            expose();
        } else if (event == EatingEvent::redraw || event == EatingEvent::redraw_pending)
            expose();
        return pending;
    };
    // WaitedEnough samples each comparison separately and resets on wrap.
    auto waited = [&](i32& stamp, i16 delay) {
        if (next_tick(edit) < stamp || stamp + delay <= next_tick(edit)) {
            stamp = next_tick(edit);
            return true;
        }
        return false;
    };
    auto key = [&]() -> std::optional<i16> {
        if (ui.keys.empty()) return {};
        auto result = ui.keys.front();
        ui.keys = ui.keys.subspan(1);
        return result;
    };
    auto abort = [&] {
        return waited(timer.dialog_stamp, timer.dialog_delay) || key().value_or(i16{0}) != 0;
    };
    auto delay = [&](i16 picture) {
        u16 polls = 15;
        if (edit.clock && g.input && !pending) {
            auto end = timer;
            end.delay(45);
            polls = g.input->notice(notice_request(g, picture, 0, -1, end.tick - timer.tick));
            if (polls < end.tick - timer.tick) pending = true;
        }
        i32 start = next_tick(edit);
        if (pending && edit.clock && g.input) {
            for (u16 i = 0; i < polls; ++i) timer.advance();
            return;
        }
        do {
            if (edit.clock) edit.clock->advance();
        } while (!waited(start, 15) && !events() && !abort());
    };

    effect(g, "myBeginSound", {42, 0, 0x7e});
    delay(9110);
    if (ui.narrow_display) {
        g.view.eating_offset[0] = 40;
        g.view.eating_offset[1] = 35;
    }
    g.view.eating_overlay = open;
    effect(g, "myBeginSound", {45, 0, 0x7e});
    if (!pending || !edit.clock || !g.input) delay(9111);
    if (!events() && key()) {
        timer.dialog_stamp = next_tick(edit);
        timer.dialog_delay = 54;
        do {
            if (edit.clock) edit.clock->advance();
        } while (!abort() && !events());
    }
    if (open) expose();
}

// recon: DrawCurBalloons (src/ui/edit_view.c)
// Access the null-terminated list supplied by LoadStringAnt, including its sentinel.
u32 message_token(const MessageList& list, i16 index) {
    // stop: invalid
    if (!list.first) throw Fault("missing message list");
    // stop: invalid
    if (index < 0 || index > list.length) throw Fault("message index outside list");
    if (index == list.length) return 0;
    return list.first + index;
}

// recon: ABS (src/ui/view_dialog_helpers.c)
i16 absolute(i16 value) { return value < 0 ? -value : value; }

// recon: TickCount (src/platform/input_timer.asm)
// A software TickCount input is consumed only when its call is reached.
i32 next_tick(EditInput& input) {
    if (input.clock) return i32(input.clock->tick);
    // stop: host
    if (input.ticks.empty()) throw Fault("missing TickCount input");
    const i32 now = input.ticks.front();
    input.ticks = input.ticks.subspan(1);
    return now;
}

// recon: MacTickCount (src/ui/view_dialog_helpers.c)
i32 mac_tick(EditInput& input) { return next_tick(input) * 3; }

// recon: MacTickCount (src/ui/view_dialog_helpers.c)
// At a presentation boundary the reply is already in Mac ticks.
i32 sample_mac_tick(const Game& g, EditInput& input) {
    // sink: native
    return g.effects ? i32::wrap(reply(g, "MacTickCount")) : mac_tick(input);
}

// recon: SetAlarmDropState (src/ui/yellow_commands.c)
void set_alarm_drop_state(Game& g, i16 state, i16 quiet) {
    if (state) {
        if (g.player.plane == 1 && g.player.mode == 0) {
            g.view.scent_layer = 0;
            effect(g, "win_SetObjSelectedState", {0x10, state});
            g.player.drop_alarm = 1;
            if (!quiet) effect(g, "myBeginSound", {15, 0, 0x7e});
        } else if (!quiet) effect(g, "myBeginSound", {1, 0, 0x7e});
    } else {
        g.player.drop_alarm = 0;
        effect(g, "win_SetObjSelectedState", {0x10, 0});
        g.view.scent_layer = -1;
        if (!quiet) effect(g, "myBeginSound", {15, 0, 0x7e});
    }
    effect(g, "InvalEuMap", {0, 0, g.view.edit_columns, g.view.edit_rows});
}

// recon: DoLaserFire (src/ui/yellow_commands.c)
void laser_fire(Game& g, const ActionInput& input) {
    effect(g, "myBeginSound", {55, 0x8265, 0x3f});
    if (g.view.plane != 1) return;
    if (input.edit.open && input.edit_clip) edit_changed(g);
    if (input.map_open) g.view.map_pending = 1;
}

// recon: PictStrnDialog (src/ui/scenario_dialogs.c)
void picture_dialog(Game& g, ActionInput& input, i16 picture, i16 text, i16 force) {
    // sink: native
    if (g.effects) return effect(g, "PictStrnDialog", {picture, text, force});
    if (!force && !g.controls.picture_dialogs) return;
    if (input.edit.clock) run_picture_window(g, 15 * 18, picture, text);
    else modal_draws(g, input);
}

// recon: PictStrnDialog (src/ui/scenario_dialogs.c)
// recon: YellowDialog (src/ui/yellow_commands.c)
// recon: UpdateEverything (src/ui/view_dialog_helpers.c)
void modal_draws(Game& g, ActionInput& input) {
    // stop: invalid
    if (input.modal_edit_draws.empty()) throw Fault("missing modal redraw admissions");
    const i16 draws = input.modal_edit_draws.front();
    input.modal_edit_draws = input.modal_edit_draws.subspan(1);
    if (draws < 0 || (draws && !input.edit.open))
        // stop: invalid
        throw Fault("invalid modal Edit redraw admission");
    for (i16 i = 0; i < draws; ++i) edit_update_draw(g, input.edit);
}

namespace {

// recon: win_Events (src/window/events.c)
// The logical waits only observe whether an event occurred.
bool next_event(Game& g, ActionInput& input) {
    trace_audio(g, "snd_service_pending");
    if (input.edit.clock) return false; // no input inside a pass
    // stop: host
    if (input.events.empty()) throw Fault("win_Events: missing event observation");
    const bool pending = input.events.front();
    input.events = input.events.subspan(1);
    return pending;
}

// recon: DialogAbortOrCont (src/ui/view_dialog_helpers.c)
bool dialog_abort(ActionInput& input) {
    // stop: host
    if (input.dialog_abort.empty()) throw Fault("DialogAbortOrCont: missing dismissal input");
    const bool abort = input.dialog_abort.front();
    input.dialog_abort = input.dialog_abort.subspan(1);
    return abort;
}

// recon: LionDialog (src/ui/yellow_commands.c)
// YellowDeath has checked the events option. The picture and sound changes
// are external, but every frame deadline advances the shared clock stream.
void lion_dialog(Game& g, ActionInput& input) {
    // sink: native
    if (g.effects) return effect(g, "LionDialog");
    if (input.edit.clock) raise_window(g, Window::other);
    effect(g, "myBeginSound", {38, 0, 0x7e});
    trace_effect_wait(g);
    i16 frame = 1;
    const i32 end = mac_tick(input.edit) + 300;
    i32 next_frame = mac_tick(input.edit) + 30;
    auto draw_frame = [&] {
        if (mac_tick(input.edit) >= next_frame) {
            next_frame = mac_tick(input.edit) + 30;
            if (frame & 1) effect(g, "myBeginSound", {37, 0, 0x7e});
            if (++frame > 3) frame = 2;
        }
    };
    if (input.edit.clock) {
        u16 completed = 0, polls = 100;
        bool ended = false;
        auto advance = [&](u16 target) {
            while (completed < target && !ended) {
                next_event(g, input);
                ++completed;
                input.edit.clock->advance();
                ended = mac_tick(input.edit) >= end;
                if (!ended) draw_frame();
            }
        };
        if (g.input) polls = g.input->animation(notice_request(g, 9200, 0, -1, polls), advance);
        advance(polls);
        if (!ended) next_event(g, input); // dismissal before the deadline
        return close_window(g, Window::other);
    }
    while (!next_event(g, input)) {
        if (mac_tick(input.edit) >= end) break;
        // stop: invalid
        if (input.animation_open.empty()) throw Fault("LionDialog: missing window observation");
        const bool open = input.animation_open.front();
        input.animation_open = input.animation_open.subspan(1);
        if (!open) break;
        draw_frame();
    }
    modal_draws(g, input);
}

}  // namespace

// recon: SpiderDialog (src/ui/scenario_dialogs.c)
void spider_dialog(Game& g, ActionInput& input) {
    // sink: native
    if (g.effects) return effect(g, "SpiderDialog");
    if (input.edit.clock) {
        // With no input, frame changes affect pixels and sound only. The
        // text picture closes first, then the animation exposes Edit again.
        raise_window(g, Window::animation);
        auto& clock = *input.edit.clock;
        i16 frame = 0;
        effect(g, "myBeginSound", {45, frame, 0x7e});
        i32 deadline = clock.mac() + 8;
        clock.dialog_stamp = clock.tick;
        clock.dialog_delay = 8 * 18;
        u16 completed = 0, polls = clock.dialog_delay;
        auto advance = [&](u16 target) {
            while (completed < target && completed < u16(clock.dialog_delay)) {
                ++completed;
                clock.advance();
                if (clock.waited_enough(clock.dialog_stamp, clock.dialog_delay)) break;
                trace_audio(g, "snd_service_pending");
                if (clock.mac() >= deadline) {
                    deadline = clock.mac() + 8;
                    if (++frame > 3) {
                        frame = 0;
                        effect(g, "myBeginSound", {45, frame, 0x7e});
                    }
                }
            }
        };
        if (g.input) polls = g.input->animation(notice_request(g, 12000, 0, -1, polls), advance);
        advance(std::max(polls, u16{1}));
        // effect: artifact modal-rng
        const i16 text = 10047 + g.sim.below(2);
        run_picture_window(g, 15 * 18, 0, text);
        close_window(g, Window::animation);
        return;
    }
    // win_Open, myBeginSound. The logical schedule supplies dismissal
    // observations after DialogWaitInit, with redraws before the text roll.
    i16 frame = 0;
    effect(g, "myBeginSound", {45, frame, 0x7e});
    mac_tick(input.edit);
    i32 deadline = mac_tick(input.edit) + 8;
    for (;;) {
        if (dialog_abort(input) || next_event(g, input)) break;
        if (mac_tick(input.edit) >= deadline) {
            deadline = mac_tick(input.edit) + 8;
            if (++frame > 3) {
                frame = 0;
                effect(g, "myBeginSound", {45, frame, 0x7e});
            }
            // win_DrawBitMap
        }
        // myDelay(1)
    }
    modal_draws(g, input);
    // effect: artifact modal-rng
    g.sim.below(2);
    modal_draws(g, input); // PictStrnDialog
}

namespace {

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
    // effect: rule ant-speech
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
            // effect: artifact ant-speech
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
    // DrawSpider looks up the body offsets before drawing palps.
    if (spider.mode == 5) {
        // stop: invalid
        if (spider.cycle < 0 || spider.cycle >= 4) throw Fault("DrawSpider: Scycle outside DBodX");
    } else if (spider.direction < 0 || spider.direction >= 8) {
        // stop: invalid
        throw Fault("DrawSpider: SpidDir outside BodX");
    }
    auto& b = g.view.balloons;
    auto& c = b.spider;
    if (spider.mode != 5 && !(spider.mode <= 1 && spider.command < 6))
        // effect: artifact spider-palps
        g.view.palp_variant = g.sim.below(4);
    // effect: rule spider-speech
    if (!g.controls.silly) return;
    if (!g.clocks.paused && c.deadline < next_tick(input)) {
        const i32 now = next_tick(input);
        // effect: artifact spider-speech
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
        // effect: artifact spider-speech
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
    // sink: native
    if (g.effects) return effect(g, "DoEditUpdateDraw");
    if (!input.open) return;
    auto& view = g.view;
    // effect: artifact ribbons-and-colony-redraw
    if (view.edit_message && next_tick(input) > view.edit_deadline) {
        view.edit_dirty = 1;
        view.edit_message = 0;
    }
    const bool spider = spider_visible(g);
    view.palp_variant.reset();
    const auto previous = view.balloons.tokens[0];
    const auto position = view.balloons.points[0];
    const auto plane = view.balloons.planes[0];
    const bool shown = view.balloon_shown;
    ant_speech(g, input);
    if (spider) spider_speech(g, input);
    // DrawBalloons consumes the producer-valid queue, leaving its slot contents.
    // A hidden prefix can make the original index its one-element handle array
    // past the end. See game-model/fields.json, render_review/DrawBalloons.
    // effect: artifact balloon-composite
    view.balloon_shown = false;
    for (i16 i = 0; i < view.balloons.count; ++i) {
        const auto& q = view.balloons;
        if (!q.tokens[i]) break;
        if (!visible(view, q.planes[i], q.points[i][0] / view.tile_width,
                     q.points[i][1] / view.tile_height))
            continue;
        // stop: excluded DrawBalloons.hidden-prefix
        if (i != 0) throw Fault("DrawBalloons.hidden-prefix: stale queue reaches out-of-range handle slot");
        view.balloon_shown = true;
        if (g.input && (!shown || previous != q.tokens[i] || plane != q.planes[i] ||
                        position != q.points[i])) {
            const auto speaker = q.styles[i] == 10 ? Anchor::Kind::spider : Anchor::Kind::ant;
            post_message(g, q.tokens[i], Anchor{speaker, q.planes[i], q.points[i][0] / view.tile_width,
                                                q.points[i][1] / view.tile_height});
        }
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

// recon: EggBalloons, FightBalloons, QueenBalloons, RestBalloons (src/ui/edit_view.c)
void request_balloon(Game& g, std::string_view name, SpeechTarget& target, i16 x, i16 y, i16 plane) {
    // sink: native
    if (g.effects) return effect(g, name, {x, y, plane});
    report_balloon(g.view, target, x, y, plane);
}

// recon: HistUpdate (src/ui/history_window.c)
void history_update(Game& g) {
    auto& h = g.history;
    h.black_population[h.start] = g.black.adults;
    h.red_population[h.start] = g.red.adults;
    h.black_food[h.start] = g.black.food;
    h.red_food[h.start] = g.red.food;
    h.black_health[h.start] = g.black.health;
    h.red_health[h.start] = g.red.health;
    h.surface_food[h.start] = g.surface.food;
    h.expired[h.start] = i16(g.black.expired);
    h.eaten[h.start] = i16(g.black.eaten);
    h.killed[h.start] = i16(g.black.killed);
    if (h.count < 0x3f) h.count++;
    h.start = (h.start + 1) & 0x3f;
    // sink: only History clipping and win_DrawHistoryWindow. The history samples still advance.
    if (g.effects && reply(g, "win_IsWinOpen", {0x1500})) {
        effect(g, "clip_SetWin", {0x1500});
        effect(g, "win_DrawHistoryWindow", {3});
        effect(g, "clip_Off");
    }
}

// recon: DoTroph (src/ui/yellow_commands.c)
void do_troph(Game& g, i16 x, i16 y, i16 dir, ActionInput& input) {
    i16 nx = g.tables.dx[dir] + x;
    i16 ny = g.tables.dy[dir] + y;
    move_player_life(g, g.player.plane, nx, ny, g.player.type, get_dir(nx, ny, x, y) - 1);
    edit_update_draw(g, input.edit);
    eat_player_food(g, 1, input);
}

// recon: EndGameDialog (src/ui/scenario_dialogs.c)
void end_game_dialog(Game& g, std::optional<EndGameInput> input) {
    // sink: native
    if (g.effects) return effect(g, "EndGameDialog");
    if (!input && g.schedule.started) return open_end_dialog(g);
    // stop: invalid
    if (!input) throw Fault("EndGameDialog: missing result selection and scenario choice");
    if (g.controls.music) effect(g, "myBeginSong", {g.black_won ? 0x2718 : 0x271a, 0x7e});
    trace_audio(g, "mySongIsDone");
    // effect: artifact modal-rng
    if (input->select_theme) effect(g, "myBeginSong", {g.sim.rand2() + 0x2713, 0x7e});
    new_game(g, input->scenario);
}

namespace {

// recon: TooFar (src/ui/yard_window.c)
// recon: DrawSwarm (src/ui/yard_window.c)
void draw_swarm(Game& g) {
    if (g.view.mode != 0) return;
    auto& yard = g.yard;
    // effect: rule yard-swarms
    yard.swarm_center_y = yard.patch[1] * 10 + 0x2e;
    yard.swarm_center_x = yard.patch[0] * 28 - yard.patch[1] * 10 + 0xb2;
    for (Colony* colony : {&g.black, &g.red}) {
        for (i16 i = 0; i < colony->swarm_count; ++i) {
            if (i >= 16 || colony->stored_queens <= i) break;
            auto& x = colony->swarm_x[i];
            auto& y = colony->swarm_y[i];
            // Signed byte view over the unsigned SaveRec owners.
            if (i8(x) > 15 || i8(x) < -15 || i8(y) > 15 || i8(y) < -15) {
                if (colony == &g.black) {
                    // effect: artifact yard-swarms
                    x = g.sim.rand16() - 10;
                    y = g.sim.rand16() - 10;
                } else {
                    y = x = 0;
                }
            }
            // effect: artifact yard-swarms
            x += g.sim.below(3) - 1;
            y += g.sim.below(3) - 1;
        }
    }
}

// recon: yard_update_message (src/ui/yard_window.c)
void yard_message(View& v, EditInput& input) {
    // effect: artifact ribbons-and-colony-redraw
    if (v.map_message && next_tick(input) > v.map_deadline) {
        v.map_pending = 1;
        v.map_message = 0;
    }
}

}  // namespace

// recon: DrawYard (src/ui/yard_window.c)
// recon: win_DrawYardWindow (src/ui/yard_window.c)
// recon: yard_draw_content_totals (src/ui/yard_window.c)
// recon: Draw_SimYard (src/ui/yard_window.c)
// recon: DrawSimKid (src/ui/yard_window.c)
// recon: DrawRain (src/ui/yard_window.c)
void redraw_yard(Game& g, YardViewInput& input, i16 flags) {
    // Both SetMapModeAnt calls can precede win_Open when Map is closed.
    if (!input.yard_open) return;
    auto& v = g.view;
    auto& yard = g.yard;
    if (flags & 1) {
        if (v.yard_mode > 1 &&
            (v.yard_mode > 2 || v.map_pending || !(flags & 4) || v.yard_mode != v.last_yard_mode) &&
            !input.narrow_display && !(v.display_mode & 1))
            yard_message(v, input.action.edit);
        v.last_yard_mode = v.yard_mode;
    }
    if (!(flags & 2)) return;
    v.map_force = 0;
    yard_message(v, input.action.edit);
    v.raindrops.reset();
    if (v.yard_mode <= 1) {
        // effect: artifact yard-human-message
        if ((v.yard_mode || yard.boy_here) && yard.boy_frame >= 0 && !g.clocks.paused &&
            next_tick(input.action.edit) * 3 > yard.boy_message_count)
            yard.boy_message = 0;
        // recon: DrawMower (src/ui/yard_window.c)
        // effect: artifact human-text-and-audio
        if ((yard.boy_here == 3 || yard.boy_here == 4) && !g.clocks.paused)
            effect(g, "myBeginSound", {36, 0, 0x40});
        // effect: artifact yard-rain
        if (yard.rain) {
            auto& drops = v.raindrops.emplace();
            for (auto& drop : drops) {
                drop[0] = g.sim.below(400) + 50;
                drop[1] = g.sim.below(150);
            }
        }
        draw_swarm(g);
    } else {
        // effect: artifact ribbons-and-colony-redraw
        yard.colony_update = 0;
    }
    v.map_pending = v.map_force;
}

// recon: win_DrawWindow (src/window/drawing.c)
// win_Open and win_Swap synchronously request these hooks. The caller
// supplies admission, which depends on window flags and clipping.
static void open_yard(Game& g, YardViewInput& input) {
    // stop: invalid
    if (input.window_draws.empty()) throw Fault("win_DrawWindow: missing Yard draw admission");
    const i16 flags = input.window_draws.front();
    input.window_draws = input.window_draws.subspan(1);
    if (flags != 0 && flags != 2 && flags != 3)
        // stop: invalid
        throw Fault("win_DrawWindow: invalid Yard draw admission");
    input.yard_open = true;
    input.map_open = false;
    redraw_yard(g, input, flags);
}

// recon: SetMapPlane (src/ui/view_commands.c)
// recon: SetMapPlaneLocation (src/ui/view_commands.c)
// recon: SetMapModeAnt (src/ui/view_commands.c)
// SetMapPlaneLocation overwrites OldMapPlane with the newly selected plane.
// Both it and its caller set the mode and synchronously redraw.
void select_yard_plane(Game& g, YardViewInput& input) {
    auto& v = g.view;
    v.old_plane = v.plane;
    v.plane = 0;
    v.scroll_max_x = 64 - v.edit_columns;
    v.edit_mode = g.tables.edit_modes[0];
    v.old_plane = v.plane;
    v.yard = g.yard.patch;
    // effect: rule view-commands
    v.mode = 0;
    // SetYardMode can swap windows before MapToYard performs its own swap.
    if (!input.yard_open && input.map_open) open_yard(g, input);
    redraw_yard(g, input);
    // effect: rule view-commands
    v.mode = 0;
    redraw_yard(g, input);
    edit_update_draw(g, input.action.edit);
}

// recon: MapToYard (src/ui/view_dialog_helpers.c)
void map_to_yard(Game& g, YardViewInput& input) {
    if (input.yard_open) return;
    if (input.map_open) select_yard_plane(g, input);
    open_yard(g, input);
}

// recon: DrawMap (src/ui/map_window.c)
// recon: map_render_immediate (src/ui/map_window.c)
// recon: DrawMapFoot (src/ui/map_window.c)
void draw_transfer_map(Game& g, YardViewInput input) {
    if (!input.map_open) return;
    auto& v = g.view;
    if (v.mode == 0) {
        map_to_yard(g, input);
    } else {
        v.map_force = 0;
        // effect: artifact ribbons-and-colony-redraw
        if (v.map_message && next_tick(input.action.edit) > v.map_deadline)
            v.map_message = 0;
        if (v.plane == 1 && !v.hide_map_actors && g.yard.foot_here)
            v.map_force = 1;
        v.map_pending = v.map_force;
    }
    // DrawMapData only paints counters and bars.
}

// recon: DrawSimPayoff (src/ui/intro_credits.c)
// recon: SetYardMode (src/ui/view_commands.c)
static void prepare_sim_payoff(Game& g, YardViewInput& samples) {
    map_to_yard(g, samples);
    // effect: rule full-game-payoff-view
    if (g.view.yard_mode) {
        g.view.yard_mode = 0;
        redraw_yard(g, samples);
    }
    if (g.view.plane) select_yard_plane(g, samples);
    // effect: artifact full-game-payoff-view
    redraw_yard(g, samples);
}

// recon: DrawSimPayoff (src/ui/intro_credits.c)
static void run_payoff_window(Game& g, u16 elapsed) {
    auto a = inputs(g);
    auto& s = g.schedule;
    const i16 draws[] = {3, 3};
    YardViewInput view{s.open(Window::yard), a.map_open, false, a, draws};
    if (!view.yard_open) {
        std::erase(s.windows, Window::map);
        window_changed(g);
        s.windows.insert(s.windows.begin(), Window::yard);
    }
    // The logical redraw path ends at panel entry. The sound-off pass
    // clock advances only at charged polls, including the two delays.
    prepare_sim_payoff(g, view);
    auto& clock = s.clock;
    clock.delay(150, &g);
    raise_window(g, Window::other);
    const i32 deadline = clock.mac() + 0x258;
    i16 song = 0x4e23;
    clock.dialog_stamp = clock.tick;
    clock.dialog_delay = 180;
    u16 completed = 0;
    bool timed_out = false;
    auto advance = [&](u16 target) {
        while (completed < target && !timed_out) {
            // Only another poll proves the previous DialogAbortOrCont
            // was nonterminal. Dismissal skips its next cue.
            if (completed) {
                if (clock.mac() >= deadline) break;
                trace_audio(g, "mySongIsDone");
                // effect: artifact full-game-payoff-view
                if (song < 0x4e25) queue_music(g, song++);
            }
            ++completed;
            clock.advance();
            timed_out = clock.waited_enough(clock.dialog_stamp, clock.dialog_delay);
        }
    };
    if (g.input) elapsed = g.input->animation(
        notice_request(g, 16200, 0, -1, clock.dialog_delay), advance);
    advance(std::max(elapsed, u16{1}));
    if (song != 0x4e23) end_sequence(g);
    clock.delay(300, &g);
    close_window(g, Window::other);
}

// recon: DrawSimPayoff (src/ui/intro_credits.c)
void draw_sim_payoff(Game& g, const YardViewInput* input, u16 elapsed) {
    // sink: native
    if (g.effects) return effect(g, "DrawSimPayoff");
    if (!input && g.schedule.started) return run_payoff_window(g, elapsed);
    // stop: invalid
    if (!input) throw Fault("DrawSimPayoff: missing window state and redraw ticks");
    auto samples = *input;
    prepare_sim_payoff(g, samples);
    // After myDelay and win_Open, even immediate dismissal reads both timers.
    auto& action = samples.action;
    i32 next_frame = mac_tick(action.edit) + 0x1e;
    const i32 deadline = mac_tick(action.edit) + 0x258;
    i16 song = 0x4e23;
    while (!dialog_abort(action)) {
        if (mac_tick(action.edit) >= deadline) break;
        // effect: artifact full-game-payoff-view
        if (isolated_song_done(g, action) && song < 0x4e25) effect(g, "myBeginSong", {song++, 0x7e});
        if (mac_tick(action.edit) >= next_frame)
            next_frame = mac_tick(action.edit) + 8;
    }
}

// recon: mySongIsDone (src/sound/game_interface.c)
bool isolated_song_done(Game& g, ActionInput& input) {
    trace_audio(g, "mySongIsDone");
    // stop: invalid
    if (input.song_done.empty()) throw Fault("mySongIsDone: missing completion input");
    const bool done = input.song_done.front();
    input.song_done = input.song_done.subspan(1);
    return done;
}

// recon: YellowBirth (src/ui/yellow_commands.c)
void yellow_birth(Game& g, i16 plane, i16 x, i16 y, i16 type, i16 mode, ActionInput& input) {
    // sink: native
    auto event = [&] { return g.effects ? reply(g, "win_Events") != 0 : next_event(g, input); };
    auto done = [&] {
        // sink: native
        if (!g.effects) return isolated_song_done(g, input);
        trace_audio(g, "mySongIsDone");
        return reply(g, "mySongIsDone") != 0;
    };
    // sink: native
    auto tick = [&] { return g.effects ? i32::wrap(reply(g, "TickCount")) : next_tick(input.edit); };
    auto& p = g.player;
    const i16 save = g.controls.effects;
    const i16 old_type = p.type;
    // effect: artifact birth-animation
    g.controls.effects = 0;
    p.mode = 0;
    if (mode == 0) {
        p.egg = 1;
        // effect: rule birth-animation
        set_player_life(g, plane, x, y, 0, p.direction, 0xff);
    } else {
        clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
        set_player_life(g, p.plane, p.x, p.y, 0x60, p.direction, 0xff);
    }
    if (!mode) goto_my_ant(g, input.edit);
    edit_and_map_update_draw(g, input.edit);
    if (mode) {
        effect(g, "myBeginSong", {0x4e20, 0x7e});
        const i32 t = tick() + 300;
        if (input.edit.clock) trace_audio(g, "mySongIsDone");
        else while (!done()) {
            if (tick() >= t || event()) break;
            effect(g, "myDelay", {1});
        }
        set_life(g, plane, x, y, 1);
        edit_and_map_update_draw(g, input.edit);
    }
    effect(g, "win_FlushEvents");
    g.controls.effects = save;
    effect(g, "myBeginSound", {28, 0, 0x7e});
    effect(g, "myDelay", {45});
    if (input.edit.clock) input.edit.clock->delay(45, &g);
    reset_yellow_vars(g, p.plane, p.x, p.y);
    // effect: rule birth-animation
    p.nest_started = 1;
    set_player_health(g, 100);
    if (!mode) p.direction = old_type == 0x60 ? i16{2} : i16{6};
    for (i16 i = 2; i <= 7; ++i) {
        const i32 t = sample_mac_tick(g, input.edit) + 10;
        if (!mode) {
            p.egg = i;
            set_player_life(g, p.plane, p.x, p.y, 0, p.direction, 0xff);
        } else {
            set_life(g, p.plane, x, y, i);
        }
        // effect: artifact birth-animation
        edit_update_draw(g, input.edit);
        while (sample_mac_tick(g, input.edit) < t && !event()) {
            effect(g, "myDelay", {1});
            if (input.edit.clock) input.edit.clock->advance(); // the charged event poll
        }
    }
    effect(g, "win_FlushEvents");
    if (mode) {
        if (input.edit.clock) trace_audio(g, "mySongIsDone");
        else while (!done()) effect(g, "myDelay", {5});
    }
    effect(g, "myBeginSound", {49, 0, 0x7e});
    if (!mode) {
        set_player_life(g, p.plane, p.x, p.y, type, p.direction, 0xff);
    } else {
        clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
        const auto side = p.plane == 2 ? Side::black : Side::red;
        make_queen(g, side, p.x, p.y, p.direction);
        ++(p.plane == 2 ? g.black : g.red).castes[5];
        set_player_life(g, p.plane, x, y, type, p.direction ^ 4, 0xff);
        auto& colony = !p.color ? g.black : g.red;
        ++colony.castes[1];
        --colony.castes[4];
        ++colony.adults;
    }
    edit_update_draw(g, input.edit);
    trace_effect_wait(g);
    effect(g, "myBeginSong", {mode ? 0x4e21 : 0x2afd, 0x7e});
    effect(g, "SetSimCursor");
    yellow_dialog(g, input, 9101, mode + 1);
}

// recon: YellowDeath (src/ui/yellow_commands.c)
void yellow_death(Game& g, i16 cause, ActionInput& input) {
    auto& p = g.player;
    effect(g, "SetSimCursor");
    set_default_prompt(g);
    if (!p.mode && (p.type & 8)) {
        const i16 save = g.controls.effects;
        // effect: artifact modal-rng
        g.controls.effects = 0;
        if (!drop_player_object(g, p.plane, p.x, p.y, p.x, p.y, input.modifiers))
            p.type = (p.type & 0x80) | (g.tables.uncarry[(p.type & 0x78) >> 3] << 3);
        g.controls.effects = save;
    }
    goto_my_ant(g, input.edit);
    edit_and_map_update_draw(g, input.edit);
    if (cause >= 7 && cause < 10)
        anim_yellow_insane(g, p.plane, p.x, p.y, p.direction, p.type, input);
    effect(g, "SetSimCursor");
    // effect: artifact modal-rng
    auto song = [&] { effect(g, "myBeginSong", {g.sim.below(5) + 0x4e27, 0x7e}); };
    auto dialog = [&](i16 picture, i16 text) {
        if (g.controls.picture_dialogs) picture_dialog(g, input, picture, text, 1);
    };
    switch (cause.raw()) {
    case 0:
        song();
        dialog(9156, p.started_fight ? i16{10030} : i16{10032});
        break;
    case 1:
    case 2:
        if (g.controls.picture_dialogs) {
            if (cause == 1)
                spider_dialog(g, input);
            else
                lion_dialog(g, input);
        }
        ++g.black.eaten;
        song();
        anim_yellow_fight(g, p.plane, p.x, p.y, p.direction, p.type, cause, input);
        break;
    case 3:
    case 4:
        effect(g, "myBeginSound", {1, 0, 0x7e});
        dialog(0, cause == 3 ? i16{10026} : i16{10028});
        ++g.black.killed;
        break;
    case 5:
        song();
        dialog(9155, 10034);
        ++g.black.killed;
        break;
    case 6:
        song();
        dialog(9152, 10036);
        ++g.black.killed;
        break;
    case 7:
        song();
        dialog(9150, 10038);
        ++g.black.killed;
        break;
    case 8:
        song();
        dialog(9154, 10040);
        ++g.black.expired;
        break;
    case 9:
        song();
        dialog(9151, 10042);
        ++g.black.killed;
        break;
    case 10:
        ++g.black.killed;
        anim_yellow_fight(g, p.plane, p.x, p.y, p.direction, p.type, 10, input);
        dialog(9156, 10045);
        break;
    }
    if (cause >= 1 && cause <= 2) yellow_dialog(g, input, 9100, 0);
    // sink: native
    if (g.effects) effect(g, "UpdateEverything");
    else if (input.edit.clock) redraw_windows(g);
    else modal_draws(g, input);
    if (!p.mode) clear_player_life(g, p.plane, p.x, p.y, p.type, p.direction);
    effect(g, "SetSimCursor");
    unrecruit(g, 1);
    if (p.drop_alarm) set_alarm_drop_state(g, 0, 1);
    i16 found = 0;
    i16 life;
    // Each search includes the extra slot at the exclusive list end.
    auto find = [&](auto& list, i16 plane, bool egg) {
        for (i16 i = list.end; i >= 0; --i) {
            const i16 t = list.type[i];
            if (t != 0 && (egg ? t < 8 : (t > 7 && t < 0x68))) {
                if (!egg) life = t;
                list.type[i] = 0;
                p.reborn_y = list.y[i];
                p.reborn_x = list.x[i];
                // T < 0x68 includes a black queen head across the right edge.
                if (plane == 1) {
                    g.surface.displaced[i] = {};
                    surface_life_byte(g, p.reborn_x, p.reborn_y) = 0;
                }
                else nest_life_byte(g, plane == 2 ? Side::black : Side::red, p.reborn_x, p.reborn_y) = 0;
                found = egg ? i16{1} : i16{2};
                p.plane = plane;
                break;
            }
        }
    };
    find(g.black.nest.ants, 2, true);
    if (!found) find(g.black.nest.ants, 2, false);
    if (!found) find(g.surface.ants, 1, false);
    if (!found) find(g.red.nest.ants, 3, false);
    if (!found) {
        if (g.type <= game_type::quick) {
            g.over = 1;
            g.black_won = 0;
            return;
        }
        if (g.type == game_type::full) {
            if (g.yard.black_colonies < 2) {
                g.over = 1;
                g.black_won = 0;
                picture_dialog(g, input, 0, 10056, 1);
            } else {
                picture_dialog(g, input, 0, 10058, 1);
                special_transfer(g, input);
            }
            return;
        }
        // stop: invalid
        if (g.type != game_type::experimental) throw Fault("YellowDeath: unknown game type");
        // YellowDeath.experimental-empty. The stack check left its return
        // IP at BP-4. No successful search replaced the low byte.
        life = 0x2c;
    }
    if (found == 1) {
        if (p.type == 0x60) p.type = 0x10;
        yellow_birth(g, p.plane, p.reborn_x, p.reborn_y, p.type, 0, input);
    } else {
        p.mode = 0;
        set_player_life(g, p.plane, p.reborn_x, p.reborn_y, life & 0xf8, p.direction,
                        (life & 0xf8) + p.direction);
        reset_yellow_vars(g, p.plane, p.reborn_x, p.reborn_y);
        set_player_health(g, 100);
        goto_my_ant(g, input.edit);
        edit_and_map_update_draw(g, input.edit);
        picture_dialog(g, input, 0, 10059, 1);
    }
}

}  // namespace simant
