#pragma once

#include "draw.hpp"
#include "simant/observe.hpp"

namespace play {
using simant::Command;
using simant::Game;
using K = Command::Kind;

struct Assets {
    simant::resources::Database graphics, shared;
    simant::resources::Font first, second, third, fourth, bios;
    simant::render::Renderer renderer;
    explicit Assets(const std::filesystem::path&);
    Assets(const Assets&) = delete;
};

// Only the driver owns a mutable Game. The presentation reads the public
// observations, including the anchor captured at posting time.
class Session final : private simant::SessionInput {
    std::unique_ptr<Game> storage;
    std::optional<simant::Notification> advice;
    simant::u16 notice(const simant::Request&) override;
    Command relocate(const Game&, const simant::Request&) override;
    void posted(const simant::Notification&) override;
public:
    Session(const Assets&, int mode, unsigned seed, const simant::AudioData* = nullptr);
    Session(const Session&) = delete;
    const Game& game() const { return *storage; }
    std::optional<simant::Notification> warning() const;
    void issue(Command);
    bool pass();
    std::vector<simant::AudioRequest> audio();
};

bool in_yard(const Game&);
int mode_number(std::string_view);
void script(Session&, int passes);

enum class Local { none, zoom_in, zoom_out, sound };
using Action = std::variant<Local, Command>;
enum class Icon { none, menu, messages, records, pause, guide, sound, brackets, triangle, mouse };
struct Target {
    std::string name;
    struct Verb { std::string label, key; Command command; };
    std::vector<Verb> verbs;
};
Target target(const Game&, int x, int y);

struct View {
    int width, height;
    float display_scale=1;
    int zoom=0;
    int mouse_x=-1, mouse_y=-1;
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
};
struct Layout {
    Box screen, top, world, strip;
    int scale, zoom, left, top_pixel;
    bool yard;
    Box portrait{}, menu{}, pointed{};
    std::vector<Item> items{};
    std::vector<Target::Verb> verbs{};
    int px(int n) const { return (n*scale+50)/100; }
    Box cell(int x,int y) const;
    Action click(int x,int y) const;
    Action shortcut(std::string_view) const;
};
Layout layout(Type&, const Session&, View);
Layers draw(const Assets&, const Session&, const Layout&);
} // namespace play
