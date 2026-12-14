#pragma once
#include "world.hpp"
#include <simant/decode_content.hpp>

namespace frontend {
struct Assets {
    SineTable sine;
    resources::Database graphics;
    std::shared_ptr<const resources::Content> content;
    Assets();
    String lineAt(int key, int index) const;
};
struct Order {
    String id, label, key;
    Command command;
};
class App {
public:
    App(SDL_Renderer*, const Assets&, EngineSeeds, bool randomSeeds = false);
    Ui ui;
    World world;
    bool quit{};
    const Engine& engine() const { return game; }
    void resize(int width, int height, float density, int percent = 0);
    bool frame();
    void input(Input);
    void advance(int milliseconds);
    void step(unsigned count);
    void animate(int milliseconds);
    void expose() { dirty = true; }

private:
    const Assets& assets;
    Engine game;
    EngineSeeds seeds;
    bool randomize{};
    GameState state{};
    std::optional<Individual> actor;
    bool started{}, settings{}, confirm{}, dirty{true};
    int scaleSetting{}, defaultScale{}, maxScale{}, panelTime{}, page{};
    String speed{"normal"}, advice, message, resultText, targetLabel;
    Color targetColor{};
    int messageMs{}, credit{};
    Point pointer{-1, -1}, dragOrigin{}, lastDrag{};
    bool captured{}, dragging{};
    std::optional<Location> target, cursor;
    std::vector<Order> actions;
    std::vector<Command> answers;

    void refresh();
    void apply(Command);
    void start(GameType);
    void view(Plane);
    void focusPlayer();
    void setScale(int);
    void activate(String, int value = 0);
    void point(Input);
    void aim(Action);
    void open(Location);
    void close();
    void shortcut(String);
    void notify(String);
    String reason(Admission) const;
    String caste(Caste) const;
    String name(const CellInfo&) const;
    std::vector<Order> orders(Location) const;

    std::map<int, Texture> pictures;
    void picture(int, Rect, int);
    void title();
    void play();
    void bar();
    void strip();
    void commandBar();
    void menu();
    void preferences();
    void decision();
    void orderButton(String id, String label, String key, Command command, bool selected = false);
};
} // namespace frontend
