#include "simant/world_generation.hpp"
#include "simant/presentation.hpp"

namespace simant {

// recon: InitSimYard (src/simulation/yard.c)
void init_sim_yard(Game& g) {
    g.yard.boy_message_count = 0;
    g.yard.boy_x = 0xb4;
    g.yard.boy_y = 0x49;
    g.yard.boy_turn_count = 0xc;
    g.yard.boy_wait = 0x14;
    g.yard.bird_delay = 0;
    g.yard.cat_delay = 0;
    g.yard.dog_x = 0xfa;
    g.yard.dog_y = 0x96;
    g.yard.boy_direction = 2;
    g.yard.dog_turn_count = 2;
    g.yard.boy_message = 0;
    g.yard.boy_patch_x = 0;
    g.yard.boy_patch_y = 0;
    g.yard.boy_frame = 0;
    g.yard.boy_here = 0;
    g.yard.boy_stand_count = 0;
    g.yard.node_count = 0;
    g.yard.node_number = 0;
    g.yard.bird_on = 0;
    g.yard.cat_cycle = 0;
    g.yard.cat_frame = 0;
    g.yard.cat_on = 0;
    g.yard.dog_frame = 0;
    g.yard.dog_direction = 0;
    g.yard.foot_here = 0;
    g.yard.foot_toggle = 0;
    g.yard.foot_x = 0;
    g.yard.foot_y = 0;
    g.yard.mow_x = 0;
    g.yard.mow_y = 0;
    g.yard.mowing = 0;
    g.yard.rain = 0;
    g.black.swarm_delay = 0;
    g.red.swarm_delay = 0;
    g.yard.bird_frame = 1;
    g.black.previous_colonies = 1;
    g.red.previous_colonies = 1;
    g.yard.boy_message_offset = -1;
    g.clocks.yard_cycle = -1;
}

// recon: ClrArrays (src/simulation/world_generation.c)
void clear_arrays(Game& g) {
    i16 x, y, v;

    v = 0;
    for (x = 0; x < 128; x++) {
        for (y = 0; y < 64; y++) {
            g.surface.terrain[x][y] = v;
            g.surface.life[x][y] = v;
        }
    }
    for (x = 0; x < 64; x++) {
        for (y = 0; y < 64; y++) {
            g.black.nest.terrain[x][y] = v;
            g.red.nest.terrain[x][y] = v;
            g.black.nest.exits[x][y] = v;
            g.red.nest.exits[x][y] = v;
            g.black.nest.life[x][y] = v;
            g.red.nest.life[x][y] = v;
        }
    }
    for (x = 0; x < 64; x++) {
        for (y = 0; y < 32; y++) {
            g.surface.reserved_scent[x][y] = v;
            g.surface.alarm[x][y] = v;
            g.black.home_scent[x][y] = v;
            g.black.trail_scent[x][y] = v;
            g.red.home_scent[x][y] = v;
            g.red.trail_scent[x][y] = v;
        }
    }
    for (y = 0; y < ant_ids::surface_limit; y++) {
        g.surface.ants.type[y] = v;
        g.surface.ants.mode[y] = v;
        g.surface.ants.status[y] = v;
    }
    for (y = 0; y < ant_ids::nest_limit; y++) {
        g.black.nest.ants.type[y] = v;
        g.black.nest.ants.mode[y] = v;
        g.black.nest.ants.status[y] = v;
        g.red.nest.ants.type[y] = v;
        g.red.nest.ants.mode[y] = v;
        g.red.nest.ants.status[y] = v;
    }
    for (x = 0; x < 12; x++) {
        for (y = 0; y < 16; y++) {
            g.yard.black[x][y] = v;
            g.yard.red[x][y] = v;
        }
    }
}

// recon: ClearHistory (src/ui/history_window.c)
void clear_history(Game& g, i16 fresh) {
    i16 i;

    for (i = 0; i < 64; i++) {
        g.history.black_population[i] = 0;
        g.history.red_population[i] = 0;
        g.history.black_food[i] = 0;
        g.history.red_food[i] = 0;
        g.history.black_health[i] = 0;
        g.history.red_health[i] = 0;
        g.history.surface_food[i] = 0;
        g.history.expired[i] = 0;
        g.history.eaten[i] = 0;
        g.history.killed[i] = 0;
    }
    if (fresh == 1) {
        g.history.score = 0;
        g.black.colonies_started = 1;
        g.red.colonies_started = 1;
        g.black.colonies_killed = 0;
        g.red.colonies_killed = 0;
    }
    g.history.start = 0x3f;
    g.history.count = 0;
    g.black.eaten = 0;
    g.black.expired = 0;
    g.black.killed = 0;
    g.red.eaten = 0;
    g.red.expired = 0;
    g.red.killed = 0;
    g.history.eggs_laid = 0;
    g.history.eggs_died = 0;
}

namespace {

// recon: cvtLevels2IdealCaste (src/ui/colony_controls.c)
void convert_ideal_caste(Controls& controls) {
    const auto& levels = controls.caste.levels;
    auto& ideal = controls.ideal_caste;
    ideal[0] = (u32{100} * levels[1] + 0x3fff) / 0xffff;
    ideal[1] = (u32{100} * levels[2] + 0x3fff) / 0xffff;
    ideal[2] = (u32{50} * levels[0] + 0x3fff) / 0xffff;
    ideal[3] = (u32{50} * levels[0] + 0x3fff) / 0xffff;
}

}  // namespace

// recon: initControls (src/ui/colony_controls.c)
void init_controls(Game& g) {
    if (g.effects) {
        const EffectArg size[] = {EffectArg("knobSize"), 1400};
        const auto dimensions = g.effects->call("gr_BitMapSize", size).out;
        if (dimensions.size() != 2) throw Fault("gr_BitMapSize: missing knob dimensions");
        g.view.knob_size[0] = i16::wrap(dimensions[0]);
        g.view.knob_size[1] = i16::wrap(dimensions[1]);
        const EffectArg rect[] = {4621, EffectArg("local")};
        if (g.effects->call("win_GetObjRect", rect).out.size() != 4)
            throw Fault("win_GetObjRect: missing rectangle");
    }
    auto& activity = g.controls.activity;
    auto& caste = g.controls.caste;
    activity.automatic = 1;
    caste.automatic = 1;
    activity.show_percent = 1;
    caste.show_percent = 1;
    activity.button = -1;
    caste.button = -1;
    for (i16 i = 0; i < 3; ++i) {
        activity.levels[i] = activity.defaults[i];
        activity.presets[0][i] = activity.defaults[i];
        caste.levels[i] = caste.defaults[i];
        caste.presets[0][i] = caste.defaults[i];
    }
    effect(g, "win_ModeControlChanged");
    effect(g, "win_CasteControlChanged");
    convert_ideal_caste(g.controls);
}

// recon: RandYard (src/simulation/world_generation.c)
void rand_yard(Game& g) {
    i16 i;

    clear_arrays(g);
    clear_history(g, 1);
    init_controls(g);

    g.yard.patch[0] = 11;
    g.view.yard[0] = 11;
    g.yard.patch[1] = 8;
    g.view.yard[1] = 8;

    init_sim_yard(g);

    g.controls.tool = game_tool::normal;
    g.view.last_theme_time = 0;
    g.view.time_temp = 0;
    g.view.last_theme = 0;
    g.yard.house_colonies = 0;
    g.forced_attacks = 0;
    g.black_won = 0;
    g.over = 0;
    g.yard.for_sale = 0;
    g.controls.always_healthy = 0;
    g.controls.never_hungry = 0;
    g.controls.invincible = 0;
    g.clocks.game_time = 0;

    if (g.type <= game_type::quick)
        g.view.plane = 2;
    else
        g.view.plane = 1;
    g.view.mode = g.view.plane;
    g.view.yard_mode = 0;

    for (i = 0; i < 192; i++)
        g.yard.seeds[i / 12][i % 12] = (g.runtime.below(0x7fff) - u16{0xc000}) & 0x7fff;

    g.player.nest_started = g.type == game_type::full ? i16{0} : i16{1};
    const u16 seed = g.yard.seeds[g.yard.patch[1]][g.yard.patch[0]];
    rand_world(g, seed, g.player.nest_started, 1, g.view.yard[0], g.view.yard[1]);

    if (g.player.plane <= 1) {
        g.view.surface[0] = g.player.x;
        g.view.surface[1] = g.player.y;
    } else if (g.player.plane == 2) {
        g.view.black[0] = g.player.x;
        g.view.black[1] = g.player.y;
    } else {
        g.view.red[0] = g.player.x;
        g.view.red[1] = g.player.y;
    }
}

}  // namespace simant
