#pragma once
#include "ui/ui.hpp"
#include <simant/decode_content.hpp>
#include <simant/event_content.hpp>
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
    resources::Artwork artwork;
    resources::Database graphics, shared;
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
inline const char *toolNames[] = {"inspect", "wall", "dig", "ant", "food", "scent", "spray", "return"};
inline const char *tools[] = {"antInfo", "barriers",   "excavate",   "addAnts",
                              "addFood", "dropTrails", "insecticide"};
inline const char *loads[] = {"empty", "egg", "food", "dirt", "stone"};
inline const char *speeds[] = {"slow", "normal", "fast", "ultra"};
struct Sound {
  struct State;
  std::unique_ptr<State> state;
  audio::Bank bank;
  audio::Mixer mixer;
  std::unique_ptr<SDL_AudioStream, decltype(&SDL_DestroyAudioStream)> stream{
      nullptr, SDL_DestroyAudioStream}, effects{nullptr, SDL_DestroyAudioStream};
  Sound(const std::filesystem::path &, uint16_t);
  ~Sound();
  std::function<void(audio::PlaybackRequest)> trace;
  void focus(bool);
  void reset();
  void play(AudioRequest::Kind, int);
  void interrupt();
  void pictureDone();
  void pump(int);
};
struct Camera {
  render::WorldArt art;
  Texture texture{nullptr, SDL_DestroyTexture};
  std::optional<render::WorldView> snapshot;
  Plane plane = Plane::surface;
  Rect area{};
  // The full-height rectangle is the guaranteed visible area used by
  // centring and Map. Tiling can expose more terrain along its right edge.
  Rect extra[2]{};
  bool visible(Point p) const {
    return contains(area, p) || contains(extra[0], p) || contains(extra[1], p);
  }
  double left{}, top{}, scale = 3, goal = 3;
  int zoom = 3;
  Point anchor{};
  bool following{};
  int layer{}, zoomTime{};
  struct Centre { double x, y; };
  Centre centres[4]{};
  void resetViews();
  void switchPlane(Plane);
  void remember();
  void setLayer(int);
  struct Pose {
    Location at;
    Occupant body;
    int ground = -1;
  };
  std::optional<Pose> pose;
  struct Laser {
    LaserHit from;
    Location to;
    render::Pixel ink, editHit, mapHit;
    void draw(render::Canvas, bool map) const;
  };
  std::optional<Laser> laser;
  explicit Camera(const resources::Artwork &pictures) : art(pictures) {}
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
  void releaseCapture();
  bool quit{}, activeWindow = true, dialogPressed{};
  Game(SDL_Renderer *, const Assets &, EngineSeeds, bool = false);
  const Engine &engine() const { return game; }
  void resize(int, int, float, int = 0);
  void frame();
  void input(Input);
  void focus(bool);
  void advance(int);
  void step(unsigned);
  void animate(int);
  SDL_Renderer *r;
  const Assets &assets;
  Engine game;
  EngineSeeds seeds;
  bool randomize;
  std::filesystem::path dir;
  const resources::Database &shared;
  render::Renderer art;
  Sound sound;
  // One stable address per (identity, state) in the immutable Assets bank.
  std::map<const resources::ArtFrame *, Texture> pictures;
  resources::Window ribbons[2];
  Rect authored[6]{};
  bool autoTrack{}, trails{}, assigning{}, adviceActive{}, menuFocus{};
  int heading{}, systemChild = -1, adjusting = -1, scrollPart{}, scrollGrab{}, repeatAt{};
  int flashTime{};
  String flash, letters;
  void profile(const std::filesystem::path &, bool);
  void tile();
  void fitChild(int);
  void sizeChild(int, Rect &, int, int) const;
  bool tiledNest{}, tiledYard{};
  int maxScale = 1;
  int resizeEdges{};
  const resources::ArtFrame &panel(int) const;
  int panelScale(int) const;
  Rect tiles[6]{};
  void rememberChild(int);
  int frontChild() const;
  bool childKey(const String &);
  void childMenu();
  void scrollBar(int, bool = false, bool release = false);
  void editScroll(int, int);
  void specialLetter(char);
  void centreAnt();
  void effect(int);
  void prompt(String, int = 180, bool = false);
  resources::Menu menus;
  std::vector<resources::HelpTopic> topics;
  struct Child {
    Rect rect{};
    bool open = true;
    Rect saved{}, normal{};
    int scale{};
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
  struct Graph { int series, colour; };
  std::deque<Graph> graphs;
  Ink panelInk(int) const;
  bool panelInput(const Input &);
  void helpContext(unsigned);
  bool helpArmed{}, helpSearch{};
  String helpQuery;
  std::unique_ptr<SDL_Cursor, decltype(&SDL_DestroyCursor)> questionCursor{
      nullptr, SDL_DestroyCursor};
  void armHelp(bool);
  std::optional<int> helpPopup;
  Point helpAnchor{};
  std::map<int, String> cardText;
  String cardTitle();
  unsigned cardIndex{};
  Rect definitionAnchor{};
  bool ctrl{}, shift{}, mini{},
       edgePan{};
  int displayScale = 1;
  int dpi = 1, manualScale{}, cap{}, menuH{}, drop = -1, highlight = -1,
      moving = -1, slot{}, topic{}, fileIndex{}, afterFile{};
  Rect client{}, ribbon{}, beginRect{}, scrolls[2]{};
  std::map<String, int> accelerators;
  std::vector<String> filenames;
  std::vector<int> helpBack;
  String filename, current, editTitle, alertTitle, alertBody;
  bool dirty{}, chooserLoad{}, replaceSelection{};
  size_t caret{};
  std::function<void()> alertDone;
  void messageBox(String, String, std::function<void()> = {});
  void fileCommand(int);
  void cancelFile();
  void listFiles();
  void fileSelect(int);
  void filePrompt();
  void fileText(String);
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
  void fileDialog();
  void files(bool);
  void commitFile();
  void transfer();
  void push(Rect, String, String, std::function<void()>, bool = false,
            String = {}, bool = false);
  Rect crop(int, int, int) const;
  Rect piece(Rect, std::string_view) const;
  void hotPicture(Rect, std::string_view, String, String, std::function<void()>,
                  bool = false, String = {}, bool = false, int scale = 0);
  Rect popup(int, int, Point);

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
    finish, sequence, alert
  };
  Layer layer{};
  bool started{}, yard{}, place{}, counts[2]{}, tracking{}, pressed{}, drag{},
      held{};
  int u = 1, W{}, H{}, bar{}, speed = 1, credit{}, now{}, downAt{},
      scent{}, tool{}, variant{}, mode{}, card = 128, page{}, messageTime{}, cueTime{};
  Rect map{}, wells[2]{}, health[2]{}, overlay{}, garden{};
  int dot = 1, helpLimit{};
  double mapScale = 1, mapGoal = 1, mapX{}, mapY{}, mapAX{}, mapAY{};
  Rect little{};
  struct Dialog {
    enum Type { intro, picture, spiderBite, lion, yellow, payoff } type;
    const resources::ArtFrame *art{};
    int list{};
  };
  std::deque<Dialog> dialogs;
  std::map<int, std::vector<String>> dialogText;
  int dialogMs{}, frameIndex{}, tailAt = -1;
  int lessonOrigin{};
  int scrollPosition() const;
  bool captureQuestion{};
  void finishResult();
  void intro();
  void queueDialog(const EventData &);
  void nextDialog();
  void tickDialog(int);
  void dismissDialog();
  bool dialogInput(const Input &);
  void pollLesson();
  void credits();
  void result();
  void audioRequests(std::span<const Event>, std::span<const Transition>, const Individual * = nullptr);
  void rejected(const Command &, Admission);
  void buttonSound(const Widget &);
  void yardSound();
  void chatter(const Event &);
  void balloon(Rect, int);
  void miniMap();
  void mapRaster(Rect, bool);
  void recordTrails(std::span<const Transition>);
  std::optional<Location> mapFocus;
  std::vector<Uint8> trailMap;
  Plane trailPlane{};
  int repeatStroke{};
  int mapTime{};
  bool miniPress{}, miniDrag{}, mapDrag{}, doublePress{};
  int editScent = -1;
  void mapMotion(int);
  bool mapInput(Input);
  bool viewInput(Input);
  bool holdMenu(Input);
  void orderKey(const Order &);
  void editEvent(const Event &);
  std::vector<Camera::Pose> poses(const Event &, const Individual &, int);
  void syncPose();
  void editTime(int);
  struct Scene {
    Camera::Pose pose;
    int duration;
  };
  std::deque<Scene> scenes;
  bool eventPose{};
  int variantsByTool[7]{};
  int flyout = -1;
  int ribbonCentre(int object) const;
  bool toolPress{};
  void toolCursor();
  std::map<int, std::unique_ptr<SDL_Cursor, decltype(&SDL_DestroyCursor)>> pointers;
  void toolMenu();
  void resetEdit();
  int lifeRow(const Occupant &) const;
  Texture mapImage{nullptr, SDL_DestroyTexture};
  Rect lastLens{};
  int lastScent = -1;
  Plane lastPlane{};
  void yardInput(Input);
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
    bool advice{};
    int expiry{}, retry{}, notice{}, deadline{};
    Rect dialog{};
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
  Point pointer{-1, -1}, origin{}, last{};
  Patch chosen{};
  String advice, message, speech, definition;
  Location voice{};
  std::optional<Location> cursor, target, first;
  std::optional<PlaneSnapshot> snapshot;
  std::vector<int> back;
  std::vector<Order> actions;
  Stroke stroke;
  void editTransitions(const std::vector<Transition> &);
  std::map<String, std::function<void()>> buttons;
  String tr(const String &key) const { return ui.tr(key); }
  int px(int v) const { return ui.px(v); }
  bool human() const { return state.type == GameType::experimental; }
  bool spider() const { return actor && actor->kind == Species::spider; }
  bool founder() const {
    return actor && actor->caste == Caste::new_queen && !state.player.nest_started;
  }
  void show(Layer);
  void close();
  void start(GameType);
  void focusPlayer();
  void view(Plane);
  void refresh();
  bool apply(Command);
  void teach(LessonGoal);
  void notify(String);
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
  void paintStroke(bool continuation = false);
  std::vector<String> variants(int) const;
  void fillBox(Rect, Ink, int = 0, int = 255);
  void box(Rect, Ink, bool = false);
  int width(const String &, int, bool = false);
  void text(Rect, const String &, int, Ink = pen, int = 0, bool = false, int artScale = 0);
  std::vector<String> wrap(const String &, int, int);
  const resources::ArtFrame &image(std::string_view name, int stateIndex = 0) const {
    return assets.artwork.at(name).at(size_t(stateIndex));
  }
  SDL_Texture *texture(const resources::ArtFrame &);
  void pic(const resources::ArtFrame &, Rect, int);
  void pic(std::string_view name, Rect b, int k, int index = 0) {
    pic(image(name, index), b, k);
  }
  std::unique_ptr<SDL_Cursor, decltype(&SDL_DestroyCursor)> arrowCursor{nullptr, SDL_DestroyCursor},
      busyCursor{nullptr, SDL_DestroyCursor};
  void busy();
  SDL_Cursor *makeCursor(const resources::ArtFrame &);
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
};
} // namespace frontend
