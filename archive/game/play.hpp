#pragma once

#include <array>
#include "saves.hpp"
#include "scent.hpp"
#include "simant/observe.hpp"

namespace play {
using simant::Command;
using simant::Game;
using K = Command::Kind;

struct Assets {
    std::filesystem::path directory;
    simant::resources::Database graphics, shared;
    simant::resources::Font first, second, third, fourth, bios;
    simant::render::Renderer renderer;
    std::array<std::vector<Pixel>,2> soil;
    explicit Assets(const std::filesystem::path&);
    Assets(const Assets&) = delete;
};

// Only the driver owns a mutable Game. The presentation reads the public
// observations, including the anchor captured at posting time.
class Session final : private simant::SessionInput {
    std::unique_ptr<Game> storage;
    std::optional<simant::SessionSeeds> startup;
    std::optional<simant::Request> conclusion, bulletin;
    simant::u32 posted_at{};
    simant::u16 animation(const simant::Request&,const Progress&) override;
    bool end_chooser=false;
    std::optional<simant::Notification> advice;
    std::vector<simant::Notification> log;
    std::vector<simant::u32> readings;
    std::map<simant::i16,simant::Information> articles;
    std::map<int,std::string> terms;
    const Assets& art;
    mutable std::array<std::optional<simant::scene::DrawList>,3> planes;
    simant::u16 notice(const simant::Request&) override;
    Command relocate(const Game&, const simant::Request&) override;
    void posted(const simant::Notification&) override;
public:
    // A synchronous wait returns only a command and elapsed logical polls.
    std::function<Command(const simant::Request&,const Progress&)> respond;
    Session(const Assets&, int mode, unsigned seed);
    Session(const Session&) = delete;
    bool choosing() const { return startup.has_value() || end_chooser; }
    bool ended() const { return conclusion.has_value() && !end_chooser; }
    const simant::Request* ambient() const;
    simant::Answer ask_to_save(bool quitting);
    const auto& outcome() const { return conclusion.value(); }
    const Game& game() const { return *storage; }
    std::optional<simant::Notification> warning() const;
    const auto& reading_times() const { return readings; }
    const auto& messages() const { return log; }
    void clear_messages() { log.clear(); }
    const auto& cards() const { return articles; }
    const auto& glossary() const { return terms; }
    const simant::scene::DrawList& plane_scene(int plane) const;
    const auto& soil() const { return art.soil; }
    const auto& renderer() const { return art.renderer; }
    Archive archive;
    void save_as(std::string name,int index=-1);
    void replace_game(int index,bool load_file,bool answered=false);
    void issue(Command);
    bool pass();
    std::vector<simant::AudioRequest> audio();
};

std::array<bool,6> option_flags(const Game&);
bool in_yard(const Game&);
int mode_number(std::string_view);
void script(Session&, int passes);

enum class Local { none, focus_next, practice, back_to_map, help, zoom_in, zoom_out, sound, fold_previews, fold_map, choose_scent, find, cycle_scent, close_inspection, again, choose, quit };
enum class Panel { closed, colony, records, messages, guide, pause, load, settings, credits, property, lessons };
struct Select {
    enum Kind { lesson, scroll, series, article, definition, previous, message, show, filter, clear_log, scent, locate } kind;
    int value;
};
struct FileAction {
    enum Kind { cancel, name, save, replace, load, choose_mode, start, confirm, scale, zoom } kind=cancel;
    int index=-1;
};
using Action = std::variant<Local, Command, Panel, Select, FileAction>;
enum class Icon { none, menu, messages, records, pause, guide, sound, brackets, up, down, left, right, plus, minus, close, check, chevron, silent, triangle, mouse, sprite };
struct Target {
    std::string name;
    struct Verb { std::string label, key; Command command; };
    std::vector<Verb> verbs;
};
Target target(const Game&, int x, int y);

struct Inspection {
    simant::InspectionText text;
    Image tile;
    int x,y;
};

struct View {
    int width, height;
    float display_scale=1;
    int zoom=0;
    int mouse_x=-1, mouse_y=-1;
    Panel panel=Panel::closed;
    int scroll{};
    std::array<int,4> series{0,1,4,7}; // oldest selection first, -1 for spare slots
    bool previews=true, overview=true;
    Local chooser=Local::none;
    int scent{};
    int marker=-1;
    int interface_scale{};
    FileAction pending{};
    std::filesystem::path load_after_save{};
    std::string name{}, feedback{};
    int article=139, definition{};
    std::vector<int> previous{};
    std::array<std::optional<bool>,6> options{};
    bool quit=false, help=false, pinned=false, quit_after_save=false;
    const simant::Request* prompt=nullptr;
    std::string help_message{}, focus_key{};
    bool warnings=false;
    int selected=-1, lesson=0;
    std::optional<int> destination{}; // unset offers a sole survivor, -1 returns to the map
    std::optional<simant::Anchor> location{};
    std::optional<Inspection> inspection{};
    std::optional<Command> preview{};
};
struct Item {
    Box box;
    Pixel background=clear, border=clear;
    int radius{}, shadow{};
    Mask label{};
    Pixel ink{};
    Action action{};
    std::string key{};
    Icon icon{};
    int ax{}, ay{};
    std::optional<Image> picture{};
    int magnification=1;
    std::optional<int> topic{};
    bool keycap{};
    int padding{}; // horizontal text inset for framed controls, including disabled ones
};
struct Layout {
    Box screen, top, world, strip;
    std::unique_ptr<Layout> backdrop{};
    int scale, zoom, left, top_pixel;
    bool yard, title, modal;
    Box portrait{}, menu{}, pointed{}, yard_art{};
    int yard_x(int x) const { return yard_art.x+(x*yard_art.w+256)/513; }
    int yard_y(int y) const { return yard_art.y+(y*yard_art.h+113)/226; }
    int lesson{};
    Box lesson_bar{}, notice{};
    std::optional<simant::Point> yard_hover{};
    std::optional<Command> map_choice{};
    std::optional<simant::Point> patch(int x,int y) const;
    std::vector<Item> items{}, body{};
    Box dock{}, viewport{}, visible{}, rail{}, thumb{};
    int offset{}, limit{};
    std::array<Box,2> triangles{}, charts{};
    std::string hint{}, hint_key{};
    Box focus{};
    Pixel danger=clear;
    int samples{}, scent{};
    std::optional<Field> field{};
    Box previews{}, overview{}, map{}, variants{}, inspection{};
    int right_edge() const { return dock.w ? dock.x : world.right(); }
    int reading(int x,int y) const;
    std::optional<Command> drag(int index,int x,int y) const;
    std::vector<Target::Verb> verbs{};
    int px(int n) const { return (n*scale+50)/100; }
    Box cell(int x,int y) const;
    Action click(int x,int y) const;
    Action shortcut(std::string_view) const;
};
Layout layout(Type&, const Session&, const View&);
// Zero is a reviewed gap in the original cards. An unclassified command is an error.
int guide_topic(const Command&);
int guide_topic(Panel);
int guide_topic(const simant::scene::Actor&);
void toggle_help(View&);
void explain(Session&,View&,const Layout&,int x,int y);
void apply_file(Session&,View&,FileAction);
void apply_action(Session&, View&, const Layout&, const Action&);
Layers draw(const Assets&, const Session&, const Layout&);
} // namespace play
