#pragma once
#include "ui/ui.hpp"
#include <simant/decode_content.hpp>
#include <simant/world_art.hpp>
#include <numeric>
#include <set>
#include <simant/mixer.hpp>
#include <simant/winhelp.hpp>
namespace frontend {
using namespace simant;
using namespace ui;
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

using std::to_string;
using Ink = unsigned;
constexpr Ink pen = 0x191919, white = 0xffffff, shade = 0x808080,
              silver = 0xf3f3f3, royal = 0x0067c0, sky = 0x55ffff,
              gold = 0xffff55, scarlet = 0xff0000;
inline Rect sub(Rect b, int x, int y, int w, int h, int k) {
  return {b.x + x * k, b.y + y * k, w * k, h * k};
}
inline Rect inset(Rect b, int d) {
  return {b.x + d, b.y + d, b.w - 2 * d, b.h - 2 * d};
}
inline Rect part(Rect b, int i, int count, int gap = 0) {
  int l = (b.w + gap) * i / count;
  return {b.x + l, b.y, (b.w + gap) * (i + 1) / count - l - gap, b.h};
}
inline SDL_FRect fr(Rect b) {
  return {float(b.x), float(b.y), float(b.w), float(b.h)};
}
inline const char *planes[] = {"yard", "surface", "blackNest", "redNest"};
inline const char *smells[] = {"off",     "alarm",    "blackHome", "blackTrail",
                               "redHome", "redTrail", "trails"};
inline const char *tools[] = {"antInfo", "barriers",   "excavate",   "addAnts",
                              "addFood", "dropTrails", "insecticide"};
inline const char *loads[] = {"empty", "egg", "food", "dirt", "stone"};
inline const char *speeds[] = {"slow", "normal", "fast", "ultra"};
struct Sound {
  audio::Bank bank;
  audio::Mixer mixer;
  std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> stream{
      nullptr, SDL_DestroyAudioStream};
  Sound(const std::filesystem::path &);
  void pump();
};
struct Camera {
  render::WorldArt art;
  Texture texture{nullptr, SDL_DestroyTexture};
  std::optional<render::WorldView> snapshot;
  Plane plane = Plane::surface;
  Rect area{};
  double left{}, top{}, scale = 3, goal = 3, vx{}, vy{};
  int zoom = 3;
  Point anchor{};
  bool following{};
  explicit Camera(const resources::Database &db) : art(db) {}
  void invalidate() { snapshot.reset(); }
  void clamp();
  void show(Location, bool = false);
  void resize(Rect);
  void pan(double, double);
  void magnify(double, Point);
  void animate(int);
  Point project(Location) const;
  std::optional<Location> pick(Point) const;
  void draw(Ui &, const Engine &, std::optional<Location>);
};
struct Game {
  Ui ui;
  Camera world;
  bool quit{};
  Game(SDL_Renderer *, const Assets &, EngineSeeds, bool = false);
  const Engine &engine() const { return game; }
  void resize(int, int, float, int = 0);
  void frame();
  void input(Input);
  void advance(int);
  void step(unsigned);
  void animate(int);
  SDL_Renderer *r;
  const Assets &assets;
  Engine game;
  EngineSeeds seeds;
  bool randomize;
  std::filesystem::path dir;
  resources::Database shared;
  resources::Font font;
  render::Renderer art;
  Sound sound;
  std::map<int, Texture> pictures;
  resources::Window ribbons[2];
  resources::Menu menus;
  std::vector<resources::HelpTopic> topics;
  struct Child {
    Rect rect{};
    bool open = true;
    Rect saved{};
  };
  Child children[6];
  std::vector<int> stack{3, 2, 1, 0, 4, 5};
  struct Mark {
    Location at;
    int scent, mode;
    bool yard;
  };
  std::optional<Mark> marks[7];
  int users[2][8] = {{15, 0, 1, 3, 7, 6, 5, 10}, {15, 0, 1, 3, 7, 6, 5, 10}};
  bool series[10] = {true, true}, ctrl{}, shift{}, only{}, mini{}, autoYard{},
       edgePan{};
  int displayScale = 1;
  int dpi = 1, manualScale{}, cap{}, menuH{}, drop = -1, highlight = -1,
      moving = -1, slot{}, topic{}, subtool{}, fileIndex{}, afterFile{};
  Rect client{}, ribbon{}, beginRect{}, scrolls[2]{};
  std::map<String, int> accelerators;
  std::vector<String> filenames;
  std::vector<int> helpBack;
  String filename, fileError, current;
  std::filesystem::path saves;
  int over(Point) const;
  void raise(int);
  void layout();
  void child(int);
  void systemMenu();
  void command(int);
  bool enabled(int) const;
  bool checked(int) const;
  void user(int);
  void bookmark(int);
  void yardSize();
  void fileDialog();
  void files(bool);
  void commitFile();
  void transfer();
  void push(Rect, String, String, std::function<void()>, bool = false,
            String = {}, bool = false);
  Rect crop(int, int, int) const;
  void hotPicture(Rect, int, int, int, String, String, std::function<void()>,
                  bool = false, String = {}, bool = false);
  Rect popup(int, int, Point);

  void scroll(int, int);
  void label(Rect, String, int, Ink);
  GameState state{};
  std::optional<Individual> actor;
  enum class Layer {
    none,
    orders,
    help,
    toolsMenu,
    options,
    switchMode,
    assign,
    about,
    status,
    population,
    load,
    save,
    confirm,
    finished,
    scenario,
    finish
  };
  Layer layer{};
  bool started{}, yard{}, place{}, counts[2]{}, tracking{}, pressed{}, drag{},
      held{};
  int u = 1, W{}, H{}, bar{}, speed = 1, credit{}, now{}, downAt{}, feedback{},
      scent{}, tool{}, variant{}, mode{}, card = 128, page{}, lesson{},
      eventPic{}, eventTime{}, messageTime{}, cueTime{}, speechTime{},
      lastClick = -1000;
  Rect map{}, wells[2]{}, health[2]{}, overlay{}, garden{};
  int dot = 1, helpLimit{}, lessonPic{};
  double mapScale = 1, mapGoal = 1, mapX{}, mapY{}, mapAX{}, mapAY{};
  Rect little{};
  std::deque<Picture> pendingPictures;
  void audioRequests();
  void chatter(const Event &);
  void balloon(Rect, int);
  void miniMap();
  void yardInput(Input);
  // WINGANT 7010 is the message surround. DOS 7010 is the button bank.
  static constexpr int yardStrip = 17010;
  struct PropertyView {
    struct LayerOrder {
      int depth, width, height;
      size_t order;
    };
    std::array<LayerOrder, 6 + 2 * 16> layers{};
    std::array<std::array<Point, 16>, 2> swarm{};
    std::optional<unsigned> step;
    int mode = -1, colonyStamp{};
    Uint16 random = 1;
    std::optional<Patch> preview, drawnPreview;
    String prompt;
    int expiry{}, retry{}, notice{}, deadline{};
    Rect dialog{};
    std::optional<resources::Font> speechFont;
    Texture surface{nullptr, SDL_DestroyTexture};
    std::vector<render::Pixel> pixels;
  } propertyView;
  void yardAction(bool placement);
  bool yardEvent(const Event &);
  bool yardCapture(Input);
  void yardNotice();
  void yardFocusLost();
  bool moveChild(Input);
  bool pressChild(Input, int);
  bool menuKey(Action);
  void fileKey(const String &);
  bool fileSelection(Action);
  void extendStroke(Input, std::optional<Location>);
  void assignButton();
  void statistics(Rect);
  void ribbonArt();
  std::map<int, resources::Image> icons;
  Point pointer{-1, -1}, origin{}, last{};
  Patch chosen{};
  String advice, message, eventText, ending, cue, speech, definition;
  Location landing{}, voice{}, previous{};
  std::optional<Location> cursor, target, first;
  std::optional<PlaneSnapshot> snapshot;
  std::vector<int> back;
  std::vector<Order> actions;
  Stroke stroke;
  std::set<std::pair<int, int>> tracks;
  std::map<String, std::function<void()>> buttons;
  String tr(const String &key) const { return ui.tr(key); }
  int px(int v) const { return ui.px(v); }
  bool human() const { return state.type == GameType::experimental; }
  bool spider() const { return actor && actor->kind == Species::spider; }
  bool founder() const { return actor && actor->caste == Caste::new_queen; }
  void show(Layer);
  void close();
  void start(GameType);
  void focusPlayer();
  void view(Plane);
  void refresh();
  bool apply(Command);
  void teach(LessonGoal);
  void notify(String);
  String original(int) const;
  String reason(Admission) const;
  String caste(Caste) const;
  String name(const CellInfo &) const;
  std::vector<Order> orders(Location) const;
  void open(Location);
  void activate(String);
  void shortcut(String);
  void point(Input);
  void go(Location, bool);
  void change(int, Point);
  std::optional<Location> pick(Point) const;
  void paintStroke();
  std::vector<String> variants() const;
  void fillBox(Rect, Ink, int = 0, int = 255);
  void box(Rect, Ink, bool = false);
  int width(const String &, int, bool = false);
  void text(Rect, const String &, int, Ink = pen, int = 0, bool = false);
  std::vector<String> wrap(const String &, int, int);
  const resources::Image &image(int) const;
  void pic(int, Rect, int = 0, Rect = {});
  Texture texture(int, int, const std::vector<render::Pixel> &);
  void control(Rect, String, String, std::function<void()>, bool = false,
               String = {}, bool = false);
  void tooltip();

  void title();
  void play();
  void header();

  void overview();
  void triangle(Rect, int);
  void local();

  void palette();
  void notices();
  void menu();
  void sheet();
  void book(Rect);
  void history(Rect);
  void property();
  void help();
  void helpOn(const String &);
  void coach();
};
} // namespace frontend
