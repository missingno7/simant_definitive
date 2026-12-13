"""Validate docs/inventory.json and regenerate docs/inventory.md (or compare with --check)."""
import argparse
import ast
from collections import Counter, defaultdict
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import sys

import stops

ROOT = stops.ROOT
DOC = ROOT / "docs/inventory.md"
AREAS = (
    "Gameplay mechanics and simulation subsystems",
    "Player actions and their availability conditions",
    "Game modes and their progression",
    "Colony management",
    "World, creature, colony and player inspection",
    "Statistics, historical data, scoring and graphs",
    "Tutorial progression and educational content",
    "Notifications, warnings, decisions and modal interactions",
    "Save and load",
    "Experimental tools",
    "Presentation-dependent simulation behaviour",
)
CLASSES = ("Essential simulation", "Semantic player functionality", "Presentation", "Platform or artifact")
STATES = ("implemented", "partial", "missing", "not-applicable")
EDITIONS = ("dos", "windows", "mac")
DISPOSITIONS = ("preserved", "adapted", "replaced", "excluded", "decision-needed")
# Scratch reports are outside the handoff. Only cite reviewed sections, never
# treat them as export IDs or evidence of a passing comparison.
REPORT_SECTIONS = {
    "xv-content": ("A", "B", "C", "Owner decisions"),
    "xv-rules": ("3.2", "3.4", "3.5", "5.4", "7.3", "9"),
    "xv-robust": ("3.1", "3.2", "3.3", "3.4", "3.5", "6.1", "6.2", "7.2", "7.3"),
}
PENDING = {f"{name} §{s}" for name, sections in REPORT_SECTIONS.items() for s in sections}
CATEGORIES = set("""
    core_simulation ant_ai strategic_yard colony_management world_generation player_control
    presentation_with_sim_effects game_orchestration tutorial_help persistence statistics_scoring
    audio_logic
""".split())


def required_function(f):
    path = f["signature"].get("declaration", {}).get("path", "")
    return f["category"] in CATEGORIES or (
        path.startswith("src/ui/") and f["category"] in {"pure_presentation", "historical_ui_window"})


def tagged(source):
    """Yield (native name, original name) at definitions only, allowing stacked tags."""
    tags, declaration = [], ""

    # Keep line breaks and hide strings and block comments.
    def clean(m):
        word = m[0]
        if word.startswith("//"):
            return word
        if word.startswith(("/*", '"', 'R"', "'")):
            return " " + "\n" * word.count("\n")
        return word

    source = stops.TOKEN.sub(clean, source)
    signature = re.compile(r"(?:[\w:<>,*&\[\] \t]+\s+)?((?:\w+::)*\w+)\s*\([^;{}]*\)"
                           r"\s*(?:const\s*)?(?:noexcept\s*)?\{")
    for line in source.splitlines():
        stripped = line.strip()
        if stripped.startswith("//"):
            if stripped.startswith("// recon:"):
                tags.extend(re.findall(r"\b\w+\b", stripped.split(":", 1)[1].partition("(")[0]))
            continue
        if not stripped or not tags:
            continue
        declaration += " " + stripped.partition("//")[0]
        if any(c in declaration for c in ";{}"):
            match = signature.match(declaration.strip())
            if match and match[1] not in stops.CONTROL:
                for name in tags:
                    yield match[1], name
            tags, declaration = [], ""


def source_index():
    definitions, guards = defaultdict(list), {}
    for folder in ("core", "reference", "app", "oracle", "resources", "render", "audio"):
        for path in sorted((ROOT / folder).rglob("*")):
            if path.suffix not in {".hpp", ".cpp"}:
                continue
            key = path.relative_to(ROOT).as_posix()
            source = path.read_text(encoding="utf-8")
            for name, tag in tagged(source):
                definitions[key + "#" + name].append(tag)
            if folder in ("core", "reference"):
                for kind, _, line, fn, msg, detail in stops.scan(key, source, None):
                    if kind in {"excluded", "missing"}:
                        guards[f"stop:{key}:{line}"] = (kind, fn, msg, detail)
    return definitions, guards


def suite(name):
    return ast.parse((ROOT / "tests" / name).read_text(encoding="utf-8"))


def live_functions():
    # Mirror Compare.report's required dispatch set. inventory() also contains
    # signatures for helpers that are never direct comparison targets.
    oracle = ROOT / "tests/oracle"
    report = (oracle / "sim_compare.py").read_text(encoding="utf-8")
    if "dispatch.update(session_handlers)" not in report or "dispatch != self.counts.keys()" not in report:
        raise ValueError("review sim_compare.py dispatch coverage")
    direct = set(re.findall(r'fn == "(\w+)"', (oracle / "sim_compare.cpp").read_text(encoding="utf-8")))
    startup = (oracle / "startup_compare.py").read_text(encoding="utf-8")
    handlers = re.search(r'session_handlers = set\("""(.*?)"""\.split\(\)\)', startup, re.S)
    if not handlers or not direct:
        raise ValueError("cannot read live comparison targets")
    return direct | set(handlers[1].split())


def scene_functions():
    names = set()
    for node in ast.walk(suite("oracle/scene_compare.py")):
        if (isinstance(node, ast.Call) and isinstance(node.func, ast.Attribute)
                and node.func.attr == "__init__" and node.args and isinstance(node.args[0], ast.Constant)):
            names.update(node.args[0].value.split())
    return names


def application_commands(commands):
    for node in suite("app_catalogue.py").body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], "id", None) == "EXCLUDED":
            return set(commands) - ast.literal_eval(node.value).keys()
    raise ValueError("cannot read application catalogue exclusions")


def application_content(content):
    """Direct assertions and card rendering in the app tests, separate from bindings."""
    source = test_source("app_input.cpp")
    scripts = (ROOT / "tests/app_scripts.py").read_text(encoding="utf-8")
    cards = numbers_in(source, "for (i16 card = NUMBER; card <= NUMBER; ++card) {"
                               "apply_command(g,{Kind::info_follow_link,card}); show(Page::info);")
    if not cards:
        raise ValueError("review app_input.cpp information card coverage")
    checked = {key for key, entry in content.items() if key.startswith("info.")
               and any(r["kind"] == 17 and int(cards[1]) <= r["id"] <= int(cards[2])
                       for r in entry["records"])}
    if cpp("command.value == 910) glossary = true;") in source and cpp("CHECK(glossary);") in source:
        checked.add("info.popup.910")
    sequence = re.search(r"if cards != \[\*range\((\d+), (\d+), (\d+)\), (\d+)\]", scripts)
    if not sequence or "if sequence != expected:" not in scripts or not (ROOT / "tests/tutorial.json").is_file():
        raise ValueError("review app_scripts.py lesson coverage")
    first, end, step, last = map(int, sequence.groups())
    lessons = {*range(first, end, step), last}
    checked.update(key for key, entry in content.items() if key.startswith("strings.tutorial_")
                   and entry["records"][0]["id"] in lessons)
    return checked


def audio_tests():
    """Names here identify native tests, not live calls into DOS."""
    audio = (ROOT / "tests/audio.cpp").read_text(encoding="utf-8")
    sound = (ROOT / "tests/app_sound.cpp").read_text(encoding="utf-8")
    scripts = (ROOT / "tests/app_scripts.py").read_text(encoding="utf-8")
    tests = set()
    boundary = cpp((ROOT / "tests/audio_boundary.cpp").read_text(encoding="utf-8"), strings=True)
    if ("simant_test(test_audio_boundary audio_boundary.cpp)" in test_cmake() and
            all(cpp(fragment, strings=True) in boundary for fragment in (
                'for (auto name : {"quick-views", "player-ant-lion", "full-loss", "random"})',
                "Output::none, Output::dac, Output::instant, Output::long_asset, Output::random,"
                " Output::no_music, Output::no_effects, Output::mute, Output::toggle",
                "oracle::snapshot(g, pass)", "g.sim.state(), g.runtime.state(), g.schedule.clock.tick",
                "reference[pass - 1] != state", "observe(*normal, pass) != observe(*muted, pass)"))):
        tests.update(("polls", "irq"))
    if "effects(bank," in audio and "CHECK(bytes == 153816)" in audio:
        tests.add("samples")
    if "songs(bank, db, model)" in audio and "CHECK(expected == actual)" in audio:
        tests.add("music")
    if "channels(bank," in audio and "buffers(bank)" in audio and "CHECK(reference == render(137))" in audio:
        tests.add("mix")
    if "CHECK(paced == single)" in sound and "CHECK(waits.animations ==" in sound:
        for name, calls in (("predator", ("yellow_death(", "for (int cause : {1, 2})")),
                            ("eating", ("eating_dialog(",)),
                            ("dialog.end_game_continue", ("continue_end_dialog(",)),
                            ("cheat.payoff_animation", ("Cheat::payoff_animation",))):
            if all(call in sound for call in calls):
                tests.add(name)
    if "recruit(5, 10) != ten" in scripts and "recruit(10, 5) != five" in scripts:
        tests.update(("logical-audio", "player.recruit"))
    return tests


def cpp(source, *, strings=False):
    """Space tokens uniformly. Comments and quoted examples cannot supply assertions."""
    return " " + " ".join('""' if not strings and m[0].startswith(('"', "'", 'R"')) else m[0]
                          for m in stops.TOKEN.finditer(source) if not m[0].startswith(("//", "/*"))) + " "


def numbers_in(source, pattern):
    """Capture integer literals at NUMBER positions in a token sequence."""
    return re.search(re.escape(cpp(pattern)).replace("NUMBER", r"(\d+)"), source)


def test_cmake():
    source = (ROOT / "tests/CMakeLists.txt").read_text(encoding="utf-8")
    return " ".join(re.sub(r"#.*", "", source).split())


def test_source(path):
    """Read an assertion suite only if it is still registered with CTest."""
    target = "test_" + Path(path).stem.removeprefix("test_")
    if not re.search(r"\bsimant_test\(\s*" + target + r"\s+" + re.escape(path) + r"(?=[ )])", test_cmake()):
        raise ValueError(f"review {target} registration")
    return cpp((ROOT / "tests" / path).read_text(encoding="utf-8"))


def assertions(source, checks):
    return {key for key, fragments in checks.items() if all(cpp(f) in source for f in fragments)}


def panel_tests():
    """Specific assertions beyond enumerating the command bindings."""
    source = test_source("app_input.cpp")
    missing_card = "if (card == 129) { CHECK(!availability(g,{Kind::info_follow_link,2}).allowed())"
    checks = {
        "body-menu": ("CHECK(button(screen,Kind::queen_drop_or_lift).y < button(screen,Kind::queen_become_worker).y)",
                      "CHECK(modified({false,true,false}).kind == Kind::spider_laser_toggle)"),
        "player.recruit": ("CHECK(screen.buttons.at(0).cmd.value == 5 && screen.buttons.at(1).cmd.value == 10)",
                           "CHECK(recruit.kind == Kind::recruit && recruit.value == 1000)"),
        "player.exchange": ("CHECK(queue.back().kind == Kind::exchange && queue.back().allow_special_exchange)",),
        "experiment.select_tool": ("CHECK(panel.expand_tool())", "CHECK(tools.size() == 23)",
                                   "if (c.subtype) CHECK(g.controls.experiment_subtypes[c.value] == *c.subtype)"),
        "triangle": ("screen.triangle", "CHECK(!a.automatic && a.levels[0] == u16{65535})",
                     "CHECK(a.levels[1] == u16{65535})"),
        "estimates": ("for (auto window : {Window::behavior,Window::caste})",
                      "CHECK(control_labels(g,window == Window::caste ? AllocationKind::caste : AllocationKind::behavior)[0] == 100)"),
        "plot": ("CHECK(black.label == 0 && black.values[62] == 9 && black.heights[62] == 36)",
                 "CHECK(red.label == 5 && red.values[63] == 20 && red.heights[63] == 80)",
                 "CHECK(history_plot(g,1,8).heights[63] == 6)"),
        "history.toggle_series": ("Kind::history_toggle_series", "CHECK(g.history.shown[1])"),
        "info.follow_link": ("CHECK(link &&", "CHECK(g.view.info_card == 130)"),
        "info.back": ("Kind::info_back", "CHECK(g.view.info_card == 128)"),
        "info.popup": ("draw(Page::popup)", "r.ui(10,910)"),
        "guide": ("article = information(g)", "CHECK(!article.title.text.empty())", missing_card),
        "info.index": (missing_card, 'option.label == "Missing encyclopedia card 2"',
                       "if (choice.kind == Kind::info_follow_link) CHECK(availability(g,choice).allowed())"),
        "info.mouth": ("if (card == 160) { CHECK(article.illustrations.size() == 1 && article.illustrations.front().key == 21004)",
                       "CHECK(article.paragraphs.size() == 1 && article.paragraphs.front().ref.key == 212)"),
        "glossary-links": ("CHECK(glossary)", "if (!std::ranges::any_of(article.links,",
                           "option.command.kind == choice.kind && option.command.value == choice.value",
                           "choice.kind != Kind::info_popup || (option.definition && !option.definition->text.empty())"),
        "lesson-material": ("CHECK(p.kind == RequestKind::lesson && p.waits && !p.content.text.empty())",
                            "CHECK(p.choices.size() == 1 && p.choices.front().meaning == Answer::proceed)",
                            "CHECK(replies.pictures.size()==56 && (replies.pictures.front().content.ref.key >> 16) == 11000)",
                            "CHECK((replies.pictures.back().content.ref.key >> 16) == 11112)"),
        "prepare-view": ("CHECK(queue[1].value >= g.view.origin[0] + g.view.columns); dispatch(g,queue);"
                         "CHECK(queue[1].value < g.view.origin[0] + g.view.columns)",),
        "identity": ("draw(Page::inspect)",),
        "view.score": ("draw(Page::score)",),
        "view.about": ("draw(Page::about,90)",),
        "view.population": ("draw(Page::population)", "image(14002,"),
        "file.select": ("CHECK(p.select_slot(3))", "CHECK(p.buttons.at(16).choice.command.value == 3)"),
        "replace-file": ("draw(Page::overwrite)", "CHECK(p.selected().command.value == 1)"),
        "panels": ("draw(Page::info)", "image(150,6,48,102,116)", "draw(Page::score)"),
    }
    checked = assertions(source, checks)
    # The text and its occurrence count matter here. Pixel geometry can change.
    for key, text in (("identity", "ui_string(r,1102,3)"), ("view.score", "ui_string(r,1010,14)"),
                      ("view.about", "ui_string(r,1700,0)"), ("info.popup", "definition.substr(0,definition.find(' '))")):
        if not numbers_in(source, f"CHECK(occurrences(p.pixels,NUMBER,r,{text},NUMBER,NUMBER,NUMBER) == 1)"):
            checked.discard(key)
    return checked


def observation_tests():
    """Targeted assertions on particular reads and command boundaries."""
    introduction = "CHECK(!information(g,true).links.empty())"
    help_goals = "CHECK(lesson_goal(43) == LessonGoal::map_help && lesson_goal(46) == LessonGoal::inspect_population)"
    target_goals = "CHECK(lesson_goal(52) == LessonGoal::forty_one_followers && lesson_goal(36) == LessonGoal::view_house)"
    checked = assertions(test_source("core/test_observe.cpp"), {
        "availability": ("CHECK(!availability(g, cmd).allowed())", "CHECK(availability(g, cmd).allowed())",
                         "CHECK(!mapping.purpose().empty())", "CHECK(!mapping.arguments().empty())"),
        "body-menu": ("for (const auto& action : player_status(g).actions) CHECK(availability(g,action).allowed())",
                      "CHECK(player.body.species == scene::Species::spider &&",
                      "CHECK(availability(g,{K::exchange_begin_or_cancel}).allowed())"),
        "session.new_game": ("menu = pending_request(g).value()", "CHECK(menu.kind == RequestKind::choose_game &&",
                             "CHECK(progress(g).name.text == start->label && !pending_request(g))"),
        "dialog.save_decision": ("question = confirm_changes(g,true).value()",
                                 "CHECK(question.kind == RequestKind::save_changes && !question.content.text.empty())",
                                 "CHECK(question.meaning(cancel) == Answer::cancel && availability(g,cancel).allowed())",
                                 "submit(g,cancel); CHECK(!pending_request(g) && progress(g).dirty)"),
        "yard-inspect": ("yard = inspect_cell(g,0,65,12)", "CHECK(yard.description && !yard.description->activity)"),
        "gauges": ("CHECK(player_status(g).warning == 7 && player_status(g).critical_warning == 10)",
                   "CHECK(colony_status(g,Side::black).warning == i16{52})",
                   "CHECK(!colony_status(g,Side::red).warning)"),
        "redraw-geometry": ("CHECK(logical_view(g).columns == 22 && logical_view(g).rows == 21)",),
        "guide": (introduction,),
        "info.start": (introduction,),
        "player-cross": ("left = inspect_cell(g,1,64,12).passage.value()", "left.surface_exit_x.value() == 53",
                         "CHECK(inspect_cell(g,2,12,0).passage->surface_exit_x.value() == 53)",
                         "CHECK(!inspect_cell(g,1,64,12).passage->surface_exit_x)"),
        "player.recruit": ("CHECK(player_status(g).followers == 1)",
                           "CHECK(player_status(g).followers == 3 && player_status(g).counted_followers == 15)"),
        "census": ("black = colony_status(g,Side::black)",
                   "CHECK(black.eggs == 1 && black.larvae == 1 && black.pupae == 1)",
                   "CHECK(colony_status(g,Side::red).larvae == 1)"),
        "plot": ("health = history_series(g,Series::red_health)",
                 "CHECK(health.unit == Unit::percent && health.count == 2 && !health.label.text.empty())",
                 "CHECK(health.samples[62] == 24 && health.samples[63] == 75)"),
        "view.score": ("score = standing(g)", "CHECK(score.stored_score == -1 && g.history.score == -1)",
                       "submit(g,{K::score})",
                       "CHECK(g.history.score == score.score.total && standing(g).rating.ref == score.rating.ref)"),
        "rating-text": ("CHECK(!tutorial(g) && !tools(g).experimental && !standing(g).rating.text.empty())",
                        "CHECK(g.history.score == score.score.total && standing(g).rating.ref == score.rating.ref)"),
        "lesson.13": ("CHECK(inspect_cell(g,1,64,12).tutorial_food_target && !inspect_cell(g,1,64,12).ground.food)",),
        "lesson-material": (help_goals, target_goals),
        "lesson.36": (target_goals,),
        "lesson.43": (help_goals,),
        "lesson.46": (help_goals,),
        "lesson.52": (target_goals,),
        "notices": ("log.events.front().content.ref == notifications(g).local->ref",
                    "log.events.back().content.ref.topic == Topic::advice",
                    "CHECK(resolve(g,ref).text == log.events.back().content.text)",
                    "CHECK(log.events.back().content.ref == notifications(g).speech.value().ref)",
                    "CHECK(log.events.back().content.ref == notifications(g).human.value().ref)"),
    })
    checked.update(assertions(test_source("core/test_game_commands.cpp"), {
        "tile-intent": ("target.kind = Kind::interact; CHECK(availability(g,target).allowed())",
                        "target.kind = Kind::attack; const auto attack = availability(g,target)",
                        "target.kind = Kind::request_food; CHECK(!attack.allowed() || !availability(g,target).allowed())"),
        "triangle": ("CHECK(top && top->weights[0] == 65535 && availability(g,*top).allowed())",
                     "CHECK(!allocation_at(AllocationKind::behavior,0,0))"),
        "dialog.choose": ("open_prompt(g,Prompt::yes_no)", "CHECK(!availability(g,{Kind::dialog_choose,2}).allowed())",
                          "CHECK(availability(g,{Kind::dialog_choose,0}).allowed())"),
        "prepare-view": ("CHECK(!dispatch(g,std::span(&focus,1)).allowed())",
                         "CHECK(g.schedule.windows.front() == front)"),
    }))
    checked.update(assertions(test_source("core/test_player_commands.cpp"), {
        "normal-inspect": ("submit(g,{Kind::experiment_inspect,12,11})", "CHECK(g.player.move && g.player.goal_x == 12 && !feedback.labels)",
                           "submit(g,{Kind::experiment_inspect,12,12})", "CHECK(feedback.labels == 3 &&"),
        "view.focus_player": ("CHECK(!refusal.allowed() && refusal.feedback && !g.lesson_temp)",
                              "CHECK_FAULT(submit(g,focus))", "CHECK(g.lesson_temp == 1 && g.audio.size() == 1 &&"),
        "yard.queen_placement_mode": ("submit(g,{Kind::yard_queen_placement_mode,1})", "CHECK(tools(g).automatic_queen_release)"),
        "yard.select_patch": ("submit(g,{Kind::yard_select_patch,11,15})", "CHECK(g.yard.selected[0] == 11 && g.yard.selected[1] == 15)"),
        "yard.mating_flight": ("g.black.fly_away = 72", "submit(g,{Kind::yard_mating_flight})", "CHECK(g.black.fly_away == 200)"),
        "map-action": ("CHECK(dispatch(g,std::span(&action,1)).allowed())", "CHECK(!g.view.origin[0] && !g.view.origin[1])"),
        "player.pick_up": ("CHECK(has(V::pick_up) && !has(V::eat))", "CHECK(has(V::eat) && !has(V::pick_up))"),
        "player.drop": ("CHECK(has(V::drop) && !has(V::pick_up))", "CHECK(!availability(g,{Kind::drop,12,10}).allowed())"),
        "relocation": ("CHECK(request.kind == RequestKind::relocate && request.choices.size() == 1)",
                       "CHECK(request.choices.front().command.value == 2 && request.choices.front().command.y == 4)",
                       "CHECK(input.calls == 2 && !live->schedule.relocating)"),
    }))
    checked.update(assertions(test_source("core/test_scene.cpp"), {
        "landscape": ("CHECK(overlay.front().ground && overlay.front().ground->food)",
                      "CHECK(overlay.front().ground->overlay == MapSource::black_trail && overlay.front().ground->intensity == 17)",
                      "CHECK(tail.actor && tail.actor->species == Species::caterpillar && tail.actor->segment == Segment::tail)"),
        "map": ("CHECK(std::get<Colour>(overview.front().content).source == MapSource::life)",
                "CHECK(std::get<Colour>(overview.at(0).content).source == MapSource::black_home)",
                "CHECK(std::get<Colour>(overview.at(0).content).intensity == 33)"),
        "spider-scene": ("CHECK_FAULT(edit(g,1,rect)); const auto actor = world(g,1,rect).back()",
                         "CHECK(actor.at.x == 5 && actor.at.y == 6 && !g.view.palp_variant)"),
        "board": ("CHECK(std::get<Patch>(passive.entries.back().content).marker == Marker::current_patch)",
                  "CHECK(bar.height == 64 && bar.side == Side::black && bar.strength == 255)"),
        "effect.yard-rain": ("passive = yard_overview(g,0)", "CHECK(passive.raining && !g.view.raindrops)",
                             "CHECK(rain == 14 && g.sim.state() == after)"),
    }))
    return checked


OBSERVED_CASES = ("quick-views", "health-warnings", "colony-weights", "full-loss", "experimental-subtypes")


# Only associate an observation with features whose data it reads. The
# independence comparison says nothing about the correctness of that data.
QUERIES = {
    "logical_view": {"redraw-geometry", "effect.view-commands"},
    "scene::world": {"landscape", "redraw-geometry", "spider-scene"},
    "scene::map": {"map", "redraw-geometry"},
    "scene::yard_overview": {"board", "redraw-geometry", "yard-actors"},
    "inspect_cell": {"normal-inspect", "identity", "landscape", "player-cross"},
    "cell_actions": {"tile-intent"},
    "last_inspection": {"identity"},
    "overview": {"board", "yard-counts"},
    "allocation": {"estimates"},
    "colony_status": {"bars", "view.population", "yard-counts", "gauges", "census"},
    "player_status": {"body-menu", "player.recruit", "gauges"},
    "history_series": {"plot", "history.inspect"},
    "progress": {"session.new_game", "status"},
    "standing": {"view.score", "rating-text", "effect.score-dialog", "status"},
    "tutorial": {"lesson-material", "lesson-loop"},
    "tools": {"experiment.select_tool"},
    "information": {"guide", "info.follow_link", "info.popup"},
    "glossary_link": {"glossary-links"},
    "notifications": {"notices"},
    "pending_request": {"dialog.end_game_continue", "dialog.choose", "relocation"},
    "save_choices": {"dialog.save_decision"},
    "game_choices": {"session.new_game", "session.cancel_new_game"},
}


def headless_tests(cases):
    """Check that the public driver is run on the suite and which passes get extra observations."""
    cmake = test_cmake()
    if ('add_test(NAME test_headless COMMAND "${Python3_EXECUTABLE}" '
            '"${PROJECT_SOURCE_DIR}/oracle/compare.py" $<TARGET_FILE:headless_compare>)' not in cmake
            or "add_executable(headless_compare oracle/headless_compare.cpp)" not in cmake
            or "add_library(headless_driver STATIC headless.cpp)" not in cmake
            or "target_link_libraries(headless_compare PRIVATE headless_driver simant_oracle)" not in cmake):
        raise ValueError("review test_headless registration")
    driver = cpp((ROOT / "tests/headless.cpp").read_text(encoding="utf-8"))
    raw = (ROOT / "tests/oracle/headless_compare.cpp").read_text(encoding="utf-8")
    harness = cpp(raw)
    for source, fragments in (
        (driver, ("submit(game,cmd)", "if (begin_pass(game))", "finish_pass(game)",
                  "after_step(game,++completed)", "after_pass(game,completed)")),
        (harness, ("headless::play(assets,script.seeds,script.game,script.commands,script.steps,observe,after_step,after_pass)",
                   "observed = oracle::snapshot(g,step)", "std::cout << observed",
                   "run.pass(*baseline,observe ? &plain : nullptr)",
                   "if (completed != run.completed || done != (completed == script.steps)) throw Fault",
                   "if (g.sim != baseline->sim || g.runtime != baseline->runtime) throw Fault",
                   "if (!g.audio_trace || g.audio_trace->calls != trace.calls) throw Fault",
                   "if (g.audio != baseline->audio) throw Fault")),
        (cpp((ROOT / "core/include/simant/step.hpp").read_text(encoding="utf-8")),
         ("struct Call {std::string_view api; Array<i32,6> args; std::size_t count{};"
          "bool music{},effects{}; u32 tick; friend bool operator==(const Call&, const Call&) = default;",)),
    ):
        for fragment in fragments:
            if cpp(fragment) not in source:
                raise ValueError(f"review headless comparison of {fragment}")

    gate = re.search(r' const bool observe = (.*?) ;', cpp(raw, strings=True))
    expected = {f'name = = "{case}"' for case in OBSERVED_CASES}
    if (not gate or set(gate[1].split(" | | ")) != expected or not set(OBSERVED_CASES) <= cases
            or cpp("if (observe && observed != plain.str()) throw Fault") not in harness
            or any(cpp(f) not in driver for f in (
                "if (observe) query(game,random)", "std::shuffle(tasks.begin(),tasks.end(),random)",
                "for (const auto& task : tasks) task()", "const auto repeats = random() % size",
                "const auto viewport = camera(plane)", "scene::world(g, i16::wrap(plane), viewport)",
                "scene::map(g, i16::wrap(mode), camera(mode))",
                "for (int plane = 1; plane <= 3; ++plane)", "tasks.push_back(tasks[random() % size])",
                "for (int mode = 1; mode <= 8; ++mode)", "for (int mode = 0; mode <= 3; ++mode)"))):
        raise ValueError("review presentation independence coverage")
    query = driver.partition(" void query ( const Game & g ,")[2].partition(" void play (")[0]
    return {name for name in QUERIES if cpp(name + "(") in query}


def read_pinned(package, manifest, component, name):
    raw = (package / component / name).read_bytes()
    if sha256(raw).hexdigest() != manifest["components"][component]["files"][name]:
        raise ValueError(f"{component}/{name} does not match the pinned manifest")
    return raw


def scenario_operations(script):
    """Translate logical-v2 inputs (oracle/scenario.cpp), including shared handlers."""
    operations = set()
    tool = None
    for event in script["commands"]:
        op = event["command"]
        if event.get("on_game_over"):
            operations.add("dialog.end_game_continue")
        if op == "cheat":
            operations.add("cheat." + event["name"])
        elif op == "tool":
            operations.add("experiment.select_tool")
            tool = event["tool"]
        elif op == "experiment":
            action = {"ant": "add_ant", "food": "add_food", "magnify": "inspect"}.get(tool, tool)
            operations.add("experiment." + action)
        elif op in ("behavior", "caste"):
            operations.add(op + (".automatic" if event["preset"] == "automatic" else ".preset"))
        elif op == "open":
            window = event["window"]
            operations.add("view.yard_mode" if window == "yard" else "view.open_" + window)
        elif op in ("new_game", "load", "save"):
            operations.add("session." + op)
        elif op in ("mating_flight", "place_queen", "select_patch", "transfer_patch",
                    "relocate_after_death", "queen_placement_mode"):
            operations.add("yard." + op)
        elif op.startswith(("spider_", "behavior_", "caste_", "player_", "colony_")):
            operations.add(op.replace("_", ".", 1))
        else:
            operations.add({"speed": "simulation.speed", "pause": "simulation.pause_toggle",
                            "plane": "view.plane", "map_mode": "view.map_scent",
                            "focus_player": "view.focus_player", "close": "window.close",
                            "silly": "options.toggle"}.get(op, "player." + op))
    return operations


def check_records(records):
    """Compare the byte ranges, including the offset inside HistGraphColors."""
    source = (ROOT / "reference/src/persistence.cpp").read_text(encoding="utf-8")
    table = source.partition("constexpr Record records[] = {")[2].partition("};")[0]
    entries = re.findall(r'\{\s*"(\w+)"\s*,\s*(\d+)(?:\s*,\s*(\d+))?\s*\}', table)
    if len(entries) != len(records):
        raise ValueError(f"save record count: expected {len(records)}, found {len(entries)}")
    for i, ((name, size, offset), row) in enumerate(zip(entries, records)):
        if (i, name, int(size), int(offset or 0)) != (
                row["index"], row["symbol"], row["byte_length"], row["interior_offset"]):
            raise ValueError(f"save record {i} ({name}) differs from export")


def evidence(package, lock):
    stops.exclusions(package, lock)  # checks the lock and contract digest
    manifest = json.loads((package / "manifest.json").read_bytes())

    def topic(name):
        return json.loads(read_pinned(package, manifest, "export", name + ".json"))

    functions = topic("functions")
    commands = {c["id"] for c in topic("commands")["commands"]}
    effects = topic("presentation-effects")
    machines = [m["machine"] for m in topic("state-machines")["machines"]]
    records = topic("save-records")["records"]
    content = topic("content")["items"]
    check_records(records)
    groups = {
        "command": commands,
        "machine": {m.get("id") or m["name"] for m in machines},
        "effect": {x["id"] for model in ("execution_model", "cross_version_registry")
                   for x in effects[model]["effects"]},
        "content": set(content),
        "save": {str(x["index"]) for x in records},
        "fn": {f["name"] for f in functions["functions"] if required_function(f)},
    }
    required = {f"{kind}:{name}" for kind, names in groups.items() for name in names}
    known = required | {"fn:" + f["name"] for f in functions["functions"]}
    coverage = json.loads(read_pinned(package, manifest, "vectors", "coverage.json"))
    vectors = set()
    for name, info in coverage["functions"].items():
        if info["portable"]:
            read_pinned(package, manifest, "vectors", name + ".json")
            vectors.add(name)
    persistence = (ROOT / "tests/oracle/persistence_compare.py").read_text(encoding="utf-8")
    if not re.search(r"for game in range\(4\):\s+before, _ = compare\(exe, game\)\s+"
                     r"compare\(exe, game, 37\)", persistence):
        raise ValueError("review persistence coverage of the four game types")
    checks = {
        "vector": vectors, "live": live_functions(), "scene": scene_functions(),
        "persistence": {f for f in ("SaveGame", "LoadGame") if f'Machine("{f}"' in persistence},
        "application": application_commands(commands),
        "app-content": application_content(content),
        "audio-test": audio_tests(),
        "panel-test": panel_tests(),
        "observe": observation_tests(),
    }
    cases = json.loads(read_pinned(package, manifest, "scenarios-v2", "results.json"))["cases"]
    checks["independence"] = headless_tests(set(cases))
    for case in cases:
        hits = read_pinned(package, manifest, "scenarios-v2", case + "/logical-hits.log")
        checks["scenario:" + case] = set(re.findall(r"^\d+ fn:(\S+)", hits.decode(), re.M))
        checks["headless:" + case] = checks["scenario:" + case]
        script = read_pinned(package, manifest, "scenarios-v2", case + "/scenario.json")
        checks["inputs:" + case] = scenario_operations(json.loads(script))
    return required, known, checks


def claim_parts(claim):
    # Replay methods include the scenario name. Query names can include C++ namespaces.
    return claim.partition(":") if claim.startswith("independence:") else claim.rpartition(":")


def validate(data, definitions, guards, package):
    required, known, checks = package or (set(), set(), {})
    remaining = required | guards.keys()
    seen, references, open_items = set(), set(), set()
    fields = {"id", "area", "title", "class", "original", "here", "state", "verified", "note",
              "presence", "difference", "disposition", "reason", "pending"}
    help_groups = []
    for row in data["items"]:
        key = row["id"]

        def require(condition, reason):
            if not condition:
                raise ValueError(f"{key}: {reason}")

        is_help = key.startswith("help.win.")
        require(row.keys() == (fields | {"help"} if is_help else fields), "missing or unexpected fields")
        presence = row["presence"]
        require(isinstance(presence, dict) and presence.keys() == set(EDITIONS)
                and all(v in ("yes", "no", "unknown") for v in presence.values()), "invalid edition presence")
        require(row["disposition"] in DISPOSITIONS, "invalid disposition")
        for field in ("reason", "difference"):
            value = row[field]
            require(isinstance(value, str) and value == value.strip() and len(value.splitlines()) <= 1,
                    f"invalid {field}")
        require(row["reason"], "empty reason")
        if "yes" in presence.values() and "no" in presence.values():
            require(row["difference"], "missing edition difference")
        if is_help:
            help_group = row["help"]
            require(isinstance(help_group, dict) and help_group.keys() == {"contexts", "count"}
                    and type(help_group["count"]) is int and help_group["count"] > 0
                    and isinstance(help_group["contexts"], str) and help_group["contexts"].strip(),
                    "invalid Windows Help group")
            help_groups.append(help_group)
        require(re.fullmatch(r"[a-z0-9][a-z0-9._-]*", key) and key not in seen, "invalid or duplicate id")
        seen.add(key)
        require(row["area"] in AREAS and row["state"] in STATES, "unknown area or state")
        if row["state"] in ("missing", "partial"):
            open_items.add(key)
        require(type(row["class"]) is int and 1 <= row["class"] <= 4, "unknown class")
        require(row["title"].strip() and row["note"].strip(), "empty title or note")
        if row["class"] == 4:
            require(re.search(r"\bRemoval (changes|preserves) gameplay\b", row["note"]), "specify removal impact")
        for field in ("original", "here", "verified", "pending"):
            values = row[field]
            require(isinstance(values, list) and all(isinstance(v, str) for v in values)
                    and len(values) == len(set(values)), f"invalid {field} list")
        original = set(row["original"])
        require(set(row["pending"]) <= PENDING, "unknown pending report section")
        require(original or "xv-content §B" in row["pending"], "no original evidence")
        if not original:
            require(row["verified"] == ["none"] and row["state"] in ("missing", "not-applicable"),
                    "pending publication alone cannot support implementation or verification")
        for kind in ("command:", "stop:"):
            require(sum(r.startswith(kind) for r in original) <= 1, f"separate items required for {kind}")
        require(row["state"] != "implemented" or row["here"], "no implementation")
        for ref in original:
            if ref.startswith("stop:"):
                require(ref in guards, f"unknown {ref}")
                require(ref not in references, f"duplicate {ref}")
                kind, _, _, detail = guards[ref]
                require(detail in row["note"], f"{ref} needs the current exclusion or question")
                require(row["state"] == ("missing" if kind == "missing" else "not-applicable"),
                        f"wrong state for {ref}")
            elif package:
                require(ref in known, f"unknown reference {ref}")
        references.update(original)
        for ref in row["here"]:
            if "#" in ref:
                require(any("fn:" + tag in original for tag in definitions.get(ref, [])),
                        f"{ref} needs a definition with a matching // recon: tag")
            else:
                require(re.fullmatch(r"(core|reference|app|oracle|resources|render|audio)/[\w/]+\.(cpp|hpp)", ref)
                        and (ROOT / ref).is_file(), f"unknown source {ref}")
        claims = row["verified"]
        require(claims and ("none" not in claims or len(claims) == 1), "invalid verification")
        for claim in claims:
            if claim == "none":
                continue
            method, _, name = claim_parts(claim)
            ref = {"application": "command:", "app-content": "content:"}.get(method, "fn:") + name
            if method in {"audio-test", "panel-test", "observe"}:
                require(name == key, f"unrelated claim {claim}")
            elif method == "independence":
                require(key in QUERIES.get(name, ()), f"unrelated claim {claim}")
            else:
                require(ref in original, f"unrelated claim {claim}")
            if package:
                require(not method.startswith("inputs:"), f"unknown comparison {method}")
                require(name in checks.get(method, ()), f"no evidence for {claim}")
                if method.startswith(("scenario:", "headless:")):
                    commands = {v[8:] for v in original if v.startswith("command:")}
                    inputs = checks.get("inputs:" + method.split(":", 1)[1], set())
                    require(not commands or commands & inputs, f"no matching command for {claim}")
    if help_groups and (len({g["contexts"] for g in help_groups}) != 13 or len(help_groups) != 13
                        or sum(g["count"] for g in help_groups) != 339):
        raise ValueError("expected 13 distinct Windows Help groups covering 339 topics")
    priorities = data.get("priorities", [])
    if len(set(priorities)) != len(priorities) or not set(priorities) <= open_items:
        raise ValueError("priorities must be distinct missing or partial items")
    for ref, reason in data["unassigned"].items():
        if not reason.strip() or ref in references or ref.startswith("stop:") or (package and ref not in required):
            raise ValueError(f"invalid unassigned entry {ref}")
    missing = remaining - references - data["unassigned"].keys()
    if missing:
        raise ValueError("unaccounted references: " + ", ".join(sorted(missing)))


def gaps(row):
    if row["state"] in ("missing", "partial"):
        return row["state"]
    if row["state"] == "not-applicable":
        return ""
    claims = row["verified"]
    if claims == ["none"]:
        return "no comparison"
    direct = {v.split(":")[1] for v in claims if v.split(":")[0] in
              ("live", "vector", "scene", "persistence")}
    if not direct:
        return "native test or first hit only"
    uncovered = [ref[3:] for ref in row["original"] if ref.startswith("fn:") and ref[3:] not in direct]
    if uncovered:
        return "no direct comparison for " + ", ".join(uncovered)
    if any("app-content:" + ref[8:] not in claims for ref in row["original"]
           if ref.startswith("content:strings.")):
        return "no specific application check cited for at least one text"
    if any(ref.startswith(("command:", "effect:")) for ref in row["original"]):
        if not any(c.startswith(("scenario:", "headless:", "persistence:", "panel-test:", "observe:")) for c in claims):
            return "no scenario, persistence, panel or observation check cited"
    return ""


def group(values):
    parts = defaultdict(list)
    for value in values:
        prefix, _, name = claim_parts(value)
        parts[prefix].append(name)
    return "<br>".join((k + " " if k else "") + ", ".join(v) for k, v in parts.items())


def render(data, lock):
    rows = data["items"]
    findings = [(row, reason) for row in rows if (reason := gaps(row))]
    assigned = Counter(ref.partition(":")[0] for ref in {r for item in rows for r in item["original"]})
    stamp = sha256(json.dumps([data, lock], sort_keys=True).encode()).hexdigest()
    lines = ["<!-- Generated by python tools/inventory.py from docs/inventory.json -->",
             f"<!-- Pinned inventory {stamp} -->", "# Feature inventory", "",
             f"{len(rows)} items at reconstruction `{lock['git_revision'][:12]}`. "
             "The [owner decisions](decisions.md) D11–D17 and [reassessment](reassessment.md) define the modern game. "
             "See [core stops](stops.md) and [logical view effects](view-effects.md) for the DOS reference.", "",
             "[Edition differences](#edition-differences) · [Decisions needed](#decisions-needed) · "
             "[Windows Help](#windows-help) · [Priority findings](#priority-findings)", "",
             "Disposition and reason describe the product target. A disposition accounts for a feature: preserved or adapted does not promise an identical implementation or a dedicated control. State, evidence and scope describe current coverage. "
             "A DOS comparison cannot verify a Windows correction. The rule items cover each choice in "
             "[reassessment section 2](reassessment.md#2-what-the-windows-reconstruction-changes).", "",
             "Edition columns follow DOS / Windows / Macintosh. Presence concerns the named operation or content, "
             "even if its entry point is uncertain. Mac lesson presence concerns the exercise or predicate. "
             "An unknown leaves the comparison open. A blank difference means no further difference was established.", "",
             "References marked **pending publication** identify sections of "
             "`simant_recon/build/workers/<report>/REPORT.md` outside the pin. "
             "The original IDs use xv-content A and C, supplemented by xv-rules and xv-robust. "
             "Section C gives aggregate coverage. The remaining PC entries follow the shared baseline except "
             "for the separate command preview and DOS-only retain-load modifier. Mac simulation presence "
             "also uses the operations in `simant_recon/docs/mac-comparison.md` and "
             "`evidence/semantic/mac/differences.json`. Direct evidence takes precedence over report totals, "
             "including the pinned `presentation-effects.json` Mac branches and Windows defect comparisons. "
             "The comparison is static and makes no claim of complete edition parity.", "",
             f"Assigned references cover {assigned['command']} commands, {assigned['machine']} state machines, "
             f"{assigned['effect']} effect families, {assigned['content']} content entries, "
             f"{assigned['save']} save records, {assigned['fn']} original functions and "
             f"{assigned['stop']} excluded or unimplemented stops.", "",
             "Implemented refers to the stated behavior in the supported logical profile. "
             "Partial includes semantics confined to the reference application. "
             "Not-applicable marks exclusions from the stated scope. Class 4 notes assess removing the original constraint.",
             "", "Evidence names refer to the pinned export. Save numbers are zero-based stream indices. "
             "A source name after # is checked against its reconstruction tag. "
             "File references identify surrounding code or the boundary where support ends.", "",
             "Vector and live name function comparisons. Scene compares ordered draws. Persistence compares bytes and load state. "
             "Application checks input bindings only. App-content checks the tutorial sequence in tests/app_scripts.py, "
             "card rendering or the glossary link to 910 in tests/app_input.cpp. "
             "Panel-test identifies specific input, label or drawing assertions in that file. "
             "Audio-test covers samples, songs and mixing in tests/audio.cpp, dialog timing and audio "
             "in tests/app_sound.cpp, per-pass independence in tests/audio_boundary.cpp or "
             "recruitment song order in tests/app_scripts.py. "
             "Observe identifies specific assertions in tests/core/test_observe.cpp, test_scene.cpp, "
             "test_game_commands.cpp or test_player_commands.cpp.", "",
             "Scenario and headless name original first hits during pinned snapshot comparisons. "
             "Scenario covers replay and the SDL app at two cadences with audio on and off. "
             "Headless runs tests/headless.cpp through the public interface and also compares pass boundaries, "
             "both random streams and audio requests with an independent replay. "
             "Command rows also require a matching scenario input. "
             "A hit does not establish a branch, a lesson, displayed content or user-visible parity. "
             "Independence names queries interleaved in shuffled order with extra calls and variable cameras in "
             f"{', '.join(OBSERVED_CASES[:-1])} and {OBSERVED_CASES[-1]}. "
             "The harness compares snapshot bytes with the plain run. This checks for side effects, "
             "without asserting the returned values or exercising every state. "
             "The evidence column identifies test scope, not results from a new live run.", ""]

    def table(headers):
        lines.extend(["| " + " | ".join(headers) + " |", "|" + "---|" * len(headers)])

    def line(*cells):
        lines.append("| " + " | ".join(str(c).replace("|", r"\|").replace("\n", " ") for c in cells) + " |")

    def counts(title, items):
        counts = Counter(x["state"] for x in items)
        line(title, *(counts[k] for k in STATES), len(items))

    def link(row):
        return f'[`{row["id"]}`](#item-{row["id"]})'

    def presence(row):
        return "/".join(row["presence"][k] for k in EDITIONS)

    dispositions = Counter(row["disposition"] for row in rows)
    table([*DISPOSITIONS, "Total"])
    line(*(dispositions[k] for k in DISPOSITIONS), len(rows))
    lines.append("")
    table(["Area", *STATES, "Total"])
    for area in AREAS:
        counts(f"[{area}](#{slug(area)})", [x for x in rows if x["area"] == area])
    counts("All", rows)
    lines.append("")
    table(["Class", *STATES, "Total"])
    for n, label in enumerate(CLASSES, 1):
        counts(f"{n}. {label}", [x for x in rows if x["class"] == n])
    lines.extend(["", "[Priority findings](#priority-findings) · "
                  "[Gaps and verification limits](#gaps-and-verification-limits) · [Unassigned](#unassigned)"])
    lines.extend(["", "## Decisions needed", ""])
    if dispositions["decision-needed"]:
        table(["Item", "Alternatives"])
        for row in rows:
            if row["disposition"] == "decision-needed":
                line(link(row), row["reason"])
    else:
        lines.append("None.")
    lines.extend(["", "## Windows Help", "",
                  "Context IDs are hexadecimal. Ranges can have gaps. Counts follow authored titles, "
                  "including FD49 and FD4A without numeric mappings. Equivalent DOS Info subjects may exist.", ""])
    table(["Subject", "Context or title IDs", "Topics"])
    groups = [r for r in rows if "help" in r]
    for row in groups:
        line(f'[{row["title"]}](#item-{row["id"]})', row["help"]["contexts"], row["help"]["count"])
    line("Total", "", sum(r["help"]["count"] for r in groups))
    lines.extend(["", "## Edition differences", ""])
    table(["Item", "DOS/Windows/Mac", "Difference", "Disposition"])
    for row in rows:
        if row["difference"]:
            line(link(row), presence(row), row["difference"], row["disposition"])
    for area in AREAS:
        lines.extend(["", "## " + area, ""])
        table(["Feature", "Class", "DOS/Windows/Mac", "Modern game", "State",
               "Original", "Here", "Evidence", "Scope or gap"])
        for row in rows:
            if row["area"] == area:
                refs = [group(row["original"])] if row["original"] else []
                if row["pending"]:
                    refs.append("Pending publication — " + ", ".join(row["pending"]))
                line(f'<a id="item-{row["id"]}"></a>{row["title"]} <br><code>{row["id"]}</code>',
                     row["class"], presence(row), f'**{row["disposition"]}**<br>{row["reason"]}',
                     row["state"], "<br>".join(refs),
                     "<br>".join(f'[{ref}](../{ref.partition("#")[0]})' for ref in row["here"]) or "—",
                     group(row["verified"]), row["note"])
    lines.extend(["", "## Unassigned", ""])
    lines.extend([f"- {ref} — {reason}" for ref, reason in data["unassigned"].items()] or ["None."])
    limits = sum(row["state"] == "implemented" for row, _ in findings)
    lines.extend(["", "## Gaps and verification limits", "",
                  f"This list includes every missing or partial feature and {limits} implemented items with "
                  "limited evidence. It flags functions without direct comparisons, string entries without a "
                  "specific application check, and commands or effects without a cited scenario, persistence "
                  "or targeted panel or observation check. The first applicable reason is shown. Shared handlers still need individual "
                  "branch review.", ""])
    if data.get("priorities"):
        lines.extend(["### Priority findings", ""])
        by_id = {row["id"]: row for row in rows}
        for i, key in enumerate(data["priorities"], 1):
            row = by_id[key]
            locations = ", ".join(f'`{ref}`' for ref in row["here"])
            lines.append(f'{i}. [{row["title"]}](#item-{key}) — {row["note"]} {locations}')
        lines.extend(["", "### All gaps", ""])
    table(["Feature", "Finding", "Scope or gap"])
    for row, reason in findings:
        line(f'[{row["title"]}](#item-{row["id"]})', reason, row["note"])
    return "\n".join(lines) + "\n"


def slug(title):
    return title.lower().replace(",", "").replace(" ", "-")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    package = stops.handoff()
    lock = json.loads((ROOT / "recon.lock.json").read_bytes())
    data = json.loads((ROOT / "docs/inventory.json").read_bytes())
    if args.check and "SIMANT_HANDOFF" not in os.environ and not package.exists():
        print("inventory: no handoff, checking previously validated inventory and pin")
        exports = None
    else:
        exports = evidence(package, lock)
    validate(data, *source_index(), exports)
    page = render(data, lock)
    if args.check:
        if not DOC.exists() or DOC.read_text(encoding="utf-8") != page:
            raise ValueError("docs/inventory.md is stale. Run python tools/inventory.py")
    else:
        DOC.write_text(page, encoding="utf-8", newline="\n")
    counts = Counter(row["disposition"] for row in data["items"])
    summary = ", ".join(f"{counts[k]} {k}" for k in DISPOSITIONS)
    print(f'inventory: {len(data["items"])} items, {len(data["unassigned"])} unassigned, {summary}')


if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, TypeError, OSError) as exc:
        sys.exit(f"inventory: {exc}")
