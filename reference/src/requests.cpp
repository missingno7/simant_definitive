#include "simant/session.hpp"
#include "simant/view_commands2.hpp"
#include "session_view.hpp"

namespace simant {
namespace {
using K = Command::Kind;
using R = RequestKind;

// recon: PictureDialog, SpiderDialog (src/ui/scenario_dialogs.c)
// recon: YellowDialog, SpecialXfer (src/ui/yellow_commands.c)
// recon: GiveLesson (src/simulation/tutorial.c)
R notice_kind(i16 picture, i16 list, i16 prompt) {
    if (list >= 11000 && list <= 11112) return R::lesson;
    if (list == 1010 && prompt == 23) return R::death;
    if (list == 1010 && prompt == 24) return R::rebirth;
    if (list == 1010 && prompt == 25) return R::became_worker;
    if (picture == 9110 || picture == 9111) return R::eating;
    if (picture == 9200) return R::antlion;
    if (picture == 12000) return R::spider;
    if (picture == 16200) return R::payoff;
    switch (list.raw()) {
    case 10000: case 10002: case 10004: return R::transfer_denied;
    case 10006: case 10007: return R::transferred;
    case 10010: case 10015: return R::black_queen_lost;
    case 10012: case 10016: return R::red_queen_lost;
    case 10011: case 10056: return R::defeat;
    case 10013: case 10057: return R::victory;
    case 10020: case 10022: case 10024: return R::cheat;
    case 10026: case 10028: case 10030: case 10032: case 10034: case 10036:
    case 10038: case 10040: case 10042: case 10044: case 10045: case 10047: case 10048: return R::death;
    case 10046: return R::spider_killed;
    case 10050: return R::antlion_killed;
    case 10052: case 10055: return R::red_eliminated;
    case 10053: case 10054: return R::eviction;
    case 10058: return R::relocation_required;
    case 10059: return R::rebirth;
    // stop: invalid
    default: throw Fault("Unknown notice for text " + std::to_string(list.raw()));
    }
}
}  // namespace

// recon: DialogWaitInit (src/ui/view_dialog_helpers.c)
Request notice_request(const Game& g, i16 picture, i16 list, i16 prompt, u16 ticks) {
    Request request{notice_kind(picture, list, prompt)};
    request.illustration.key = u32(picture);
    request.ticks = ticks;
    if (prompt >= 0) request.content = content_text(g, Topic::prompt, list, prompt);
    else if (list) request.content = content_block(g, request.kind == R::lesson ? Topic::lesson : Topic::event, list);
    request.choices.push_back({Answer::proceed, {K::dialog_continue}, "Continue"});
    return request;
}

// recon: DoScenario (src/ui/scenario_dialogs.c), NewGame (src/startup/game_session.c)
Request game_choices(const Game& g) {
    Request r{R::choose_game};
    for (i16 type = 0; type <= 3; ++type)
        r.choices.push_back({Answer::new_game, {K::new_game, type}, content_text(g, Topic::mode, 1001, type).text});
    r.choices.push_back({Answer::load, {K::load}, "Load game"});
    const bool quit = !g.schedule.started || g.schedule.end_chooser;
    r.choices.push_back({quit ? Answer::quit : Answer::cancel, {K::cancel_new_game}, quit ? "Quit" : "Cancel"});
    return r;
}

Answer Request::meaning(const Command& cmd) const {
    for (const auto& reply : choices) {
        const auto& c = reply.command;
        if (c.kind == cmd.kind && (reply.meaning == Answer::cell || (c.value == cmd.value && c.y == cmd.y)))
            return reply.meaning;
    }
    // stop: invalid
    throw Fault("Reply not offered by this request");
}

const Response& Request::choice(Answer answer) const {
    const Response* found = nullptr;
    for (const auto& reply : choices) {
        if (reply.meaning != answer) continue;
        // stop: invalid
        if (found) throw Fault("Choose a specific game or patch");
        found = &reply;
    }
    // stop: invalid
    if (!found) throw Fault("Answer not offered by this request");
    return *found;
}

// recon: ui_prompt_save_discard_cancel (src/startup/game_session.c)
Request save_choices(const Game& g, bool quitting) {
    Request r{R::save_changes};
    const i16 id = quitting ? i16{128} : i16{130};
    if (!g.content || !g.content->paragraphs.contains(id))
        // stop: invalid
        throw Fault("Missing save decision text " + std::to_string(id.raw()));
    r.content = {{Topic::prompt, u32(id)}, g.content->paragraphs.at(id)};
    r.choices = {{Answer::discard, {K::dialog_save_decision, 0}, "Discard"},
                 {Answer::save, {K::dialog_save_decision, 1}, "Save"},
                 {Answer::cancel, {K::dialog_save_decision, 2}, "Cancel"}};
    return r;
}

// recon: ui_prompt_save_discard_cancel (src/startup/game_session.c)
std::optional<Request> confirm_changes(Game& g, bool quitting) {
    if (!g.dirty) return {};
    open_prompt(g, Prompt::save_decision);
    g.schedule.quitting = quitting;
    return pending_request(g);
}

// recon: SpecialXfer (src/ui/yellow_commands.c), EndGameDialog (src/ui/scenario_dialogs.c)
// recon: ui_choice_prompt (src/window/alerts.c), OpenMiniMapWin (src/ui/minimap.c)
std::optional<Request> pending_request(const Game& g) {
    const auto& s = g.schedule;
    if (s.cancelled) return {};
    if (s.relocating) {
        Request r{R::relocate};
        r.content = content_text(g, Topic::prompt, 1010, 20);
        for (i16 x = 0; x < 12; ++x)
            for (i16 y = 0; y < 16; ++y) {
                Command choice{K::yard_relocate_after_death, x, y};
                if (availability(g, choice).allowed()) r.choices.push_back({Answer::patch, choice});
            }
        return r;
    }
    if (s.prompt) {
        if (*s.prompt == Prompt::save_decision) return save_choices(g, s.quitting);
        if (*s.prompt == Prompt::retry_cancel) {
            Request retry{R::retry};
            retry.choices = {{Answer::retry, {K::dialog_choose, 0}, "Retry"},
                             {Answer::cancel, {K::dialog_choose, 1}, "Cancel"}};
            return retry;
        }
        Request r{R::confirmation};
        r.choices = {{Answer::yes, {K::dialog_choose, 0}, "Yes"}, {Answer::no, {K::dialog_choose, 1}, "No"}};
        if (*s.prompt == Prompt::yes_no_cancel) r.choices.push_back({Answer::cancel, {K::dialog_choose, 2}, "Cancel"});
        return r;
    }
    if (s.open(Window::end_game)) {
        Request r{R::result};
        r.content = content_text(g, Topic::rating, 1900, score_dialog(g).rating);
        r.illustration.key = 16100;
        r.ticks = s.clock.dialog_delay;
        r.choices.push_back({Answer::proceed, {K::end_game_continue}, "Continue"});
        return r;
    }
    if (s.end_chooser || (!s.started && s.windows.empty())) return game_choices(g);
    if (!modal_window(g)) return {};
    Request r{R::score};
    if (s.windows.front() == Window::player_help) {
        r.kind = R::player_help;
        r.illustration.key = u32(player_help_picture(g));
        r.ticks = s.clock.dialog_delay;
    } else if (s.windows.front() == Window::minimap) {
        r.kind = R::select_cell;
        Command center{K::center_tile};
        center.plane = g.view.plane;
        r.choices.push_back({Answer::cell, center, "Center on cell"});
    } else {
        r.content = content_text(g, Topic::rating, 1900, score_dialog(g).rating);
    }
    r.choices.push_back({Answer::proceed, {K::dialog_continue}, "Continue"});
    return r;
}

}  // namespace simant
