// Shared helpers, icons, and the state of the moment being shown.
"use strict";
const K = SimAntKit, C = K.content;
const Q = new URLSearchParams(location.search);
const $ = (s, r = document) => r.querySelector(s);
const $$ = (s, r = document) => [...r.querySelectorAll(s)];
function el(html) { const t = document.createElement("template"); t.innerHTML = html.trim(); return t.content.firstElementChild; }
const fmt = n => Math.round(n).toLocaleString("en-US");
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const esc = s => String(s).replace(/[&<>"]/g, c => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;" }[c]));
const sentence = s => s.replace(/\s+/g, " ").trim();

// ---- icons: 16 px grid, 1.5 px line, square ends -------------------------------------
const ICONS = {
  menu: "M2 4h12M2 8h12M2 12h12",
  pause: "M5 3v10M11 3v10",
  play: "M4 3l9 5-9 5z",
  plus: "M8 3v10M3 8h10",
  minus: "M3 8h10",
  expand: "M3 6V3h3M13 10v3h-3M3 3l4 4M13 13l-4-4",
  shrink: "M7 4v3H4M9 12V9h3M7 7L3 3M9 9l4 4",
  info: "M8 7v5M8 4v1",
  target: "M8 1v4M8 11v4M1 8h4M11 8h4",
  lens: "M2 8c2-3.5 10-3.5 12 0-2 3.5-10 3.5-12 0zM8 6.5v3",
  warn: "M8 2l6.5 11.5h-13zM8 6v4M8 11.5v.5",
  close: "M3 3l10 10M13 3L3 13",
  back: "M9 3L4 8l5 5M4 8h9",
  go: "M7 3l5 5-5 5M12 8H3",
  list: "M2 4h1M6 4h8M2 8h1M6 8h8M2 12h1M6 12h8",
  check: "M3 8l3.5 3.5L13 4",
  book: "M2 3h5l1 1 1-1h5v10H9l-1 1-1-1H2zM8 4v10",
  save: "M3 2h8l2 2v10H3zM5 2v4h5V2M5 14v-4h6v4",
  gear: "M8 5.5a2.5 2.5 0 100 5 2.5 2.5 0 000-5zM8 1v2M8 13v2M1 8h2M13 8h2M3 3l1.5 1.5M11.5 11.5L13 13M13 3l-1.5 1.5M4.5 11.5L3 13",
  queen: "M3 11l-1-6 3 3 3-5 3 5 3-3-1 6z",
  flight: "M8 13V6M8 6C6 2 3 2 2 4c1 2 4 2.5 6 2zM8 6c2-4 5-4 6-2-1 2-4 2.5-6 2z",
  home: "M2 8l6-5 6 5M4 7v6h8V7",
  drop: "M8 2c3 4 4 6 4 8a4 4 0 01-8 0c0-2 1-4 4-8z",
  flag: "M4 14V2h8l-2 3 2 3H4",
  skull: "M4 9V6a4 4 0 018 0v3l-1 1v3H5v-3zM6.5 7v1M9.5 7v1",
  food: "M5 6a2 2 0 100 4 2 2 0 000-4zM11 3a2 2 0 100 4 2 2 0 000-4zM10.5 9.5a2 2 0 100 4 2 2 0 000-4z",
  sound: "M2 6h3l4-3v10l-4-3H2zM11.5 5.5c1.3 1.3 1.3 3.7 0 5M13 3.5c2.5 2.5 2.5 6.5 0 9",
  log: "M3 2h10v12H3zM5.5 5.5h5M5.5 8h5M5.5 10.5h3",
  keys: "M1.5 4h13v8h-13zM4 6.5h1M7.5 6.5h1M11 6.5h1M4.5 9.5h7",
  up: "M3 10l5-5 5 5",
  down: "M3 6l5 5 5-5",
  arrow: "M3 8h9M8.5 4.5L12 8l-3.5 3.5",
};
const ic = (n, cls = "") => `<svg class="ic ${cls}" viewBox="0 0 16 16"><path d="${ICONS[n]}"/></svg>`;

// ---- art ------------------------------------------------------------------------------
const ART = {}; for (const a of K.art) ART[a.path] = a;
const picPath = (id, db = "HCEGANT") => `art/${db}-2-${id}.png`;
const tilePath = (rec, t) => `art/HCEGANT-9-${rec}-${String(t).padStart(3, "0")}.png`;
const DIRS = ["N", "NE", "E", "SE", "S", "SW", "W", "NW"];
// Sprite sheets: surface yellow 14, black 15, red 16; nest yellow 13, black 18, red 19.
const SHEET = { surface: { yellow: 14, black: 15, red: 16 }, nest: { yellow: 13, black: 18, red: 19 } };
// Sprite rows are the game's own caste codes (2 worker, 3 worker with food, 6 soldier, 8 new queen, 14 fight ...).
const spritePath = (where, colony, row, dir) => tilePath(SHEET[where][colony], row * 8 + (typeof dir === "number" ? dir : Math.max(0, DIRS.indexOf(dir))));
const ROW = { egg: 0, workerEgg: 1, worker: 2, workerFood: 3, male: 4, workerDirt: 5, soldier: 6, soldierFood: 7, newQueen: 8, soldierDirt: 9, queenHead: 12, queenTail: 13, fight: 14 };
let UIS = 1; // interface scale, set by layout
// An original picture at an integer number of device pixels per art pixel, inside interface-scaled layout.
function art(path, k, extra = "") {
  const a = ART[path]; const w = a ? a.width : 16, h = a ? a.height : 16;
  return `<img class="art" src="${K.url(path)}" style="width:${w * k}px;height:${h * k}px;${extra}" alt="">`;
}
// Largest integer art scale that fits a slot given in interface pixels.
const fitK = (aw, ah, sw, sh) => Math.max(1, Math.floor(Math.min(sw * UIS / aw, sh * UIS / ah) + 1e-6));

// ---- views ----------------------------------------------------------------------------
// preset: which view fills the screen.  bay: a panel docked at the right.  pop: an open pop-up.
const VIEWS = {
  menu:       { state: "quick-late", screen: "menu" },
  forage:     { state: "quick-late", preset: "field", lens: "black_homing", scene: "forage" },
  home:       { state: "brood", preset: "home", scene: "home" },
  danger:     { state: "rain", preset: "home", scene: "danger" },
  raid:       { state: "quick-late", preset: "field", scene: "raid" },
  busy:       { state: "quick-late", preset: "field", lens: "black_homing", scene: "busy" },
  colony:     { state: "quick-late", preset: "home", scene: "colony", bay: "colony", drag: "behavior" },
  history:    { state: "quick-late", preset: "home", bay: "history" },
  yard:       { state: "flight", preset: "property", scene: "yard" },
  house:      { state: "house", preset: "house", scene: "house" },
  strategic:  { state: "house", preset: "property", ymode: "strategic" },
  experiment: { state: "fight", preset: "field", scene: "experiment" },
  tutorial:   { state: "tutorial", preset: "field", scene: "tutorial" },
  guide:      { state: "brood", preset: "home", bay: "guide", scene: "home" },
  saves:      { state: "quick-late", preset: "home", bay: "saves", paused: true },
  log:        { state: "quick-late", preset: "field", bay: "log", scene: "log" },
  victory:    { state: "full-late", screen: "debrief", won: true },
  defeat:     { state: "full-loss", screen: "debrief", won: false },
};
const VIEW = VIEWS[Q.get("view")] ? Q.get("view") : "forage";
const V = Object.assign({}, VIEWS[VIEW]);
if (Q.get("preset")) V.preset = Q.get("preset");
if (Q.get("bay")) V.bay = Q.get("bay");
if (Q.get("pop")) V.pop = Q.get("pop");
const ST = K.state(Q.get("state") || V.state);
const P = ST.player, BL = ST.colonies.black, RD = ST.colonies.red, AL = ST.colonies.allocation;
const GAME = ["tutorial", "quick", "full", "experimental"][ST.game.type] || "quick";
const GAME_NAME = C.names.games[ST.game.type] || ST.game.name;

// ---- facts derived from the state -----------------------------------------------------
const PLANES = {
  "surface": { w: 128, h: 64, label: "Surface", sprites: "surface", ants: "surface", grid: "surface" },
  "black-nest": { w: 64, h: 64, label: "Black nest", sprites: "nest", ants: "black_nest", grid: "black_nest" },
  "red-nest": { w: 64, h: 64, label: "Red nest", sprites: "nest", ants: "red_nest", grid: "red_nest" },
};
const D = {};
D.plane = P.planeName;
D.me = { plane: P.planeName, x: P.x, y: P.y };
ST.options.speed = 1;                                   // staged: every kit state was saved on Ultra; a new player starts on Normal
D.holes = { black: null, red: null };
{ // nest_holes[c] is the surface column of the hole whose row is nest column c
  const hb = ST.world.nest_holes.black_nest, hr = ST.world.nest_holes.red_nest;
  hb.forEach((v, c) => { if (v && !D.holes.black) D.holes.black = { x: v, y: c }; });
  hr.forEach((v, c) => { if (v && !D.holes.red) D.holes.red = { x: v, y: c }; });
}
D.queen = {
  black: BL.queens && BL.queens[0] ? { x: BL.queens[0].x, y: BL.queens[0].y } : null,
  red: RD.queens && RD.queens[0] ? { x: RD.queens[0].x, y: RD.queens[0].y } : null,
};
D.spider = ST.creatures.spider.present ? { x: ST.creatures.spider.x / 16, y: ST.creatures.spider.y / 16 } : null;
D.followers = V.followers || 0;
D.carry = P.carrying || "Nothing";
D.raining = !!ST.yard.rain_on;
D.flood = ST.world.water_table < 64 ? ST.world.water_table : null;
D.yard = (() => {
  const y = { black: 0, red: 0, contested: 0, house: 0, houseHeld: 0, yardTiles: 0, houseTiles: 0 };
  for (const p of ST.yard.patches) {
    const isHouse = p.features.includes("house");
    if (isHouse) y.houseTiles++; else y.yardTiles++;
    if (p.holder === "black") y.black++; else if (p.holder === "red") y.red++; else if (p.holder === "contested") y.contested++;
    if (isHouse && (p.holder === "black" || p.holder === "contested")) y.houseHeld++;
  }
  return y;
})();
// history: a ring of 64 samples; put it in time order
D.hist = (() => {
  const h = ST.history, n = 64, wrapped = h.count > h.next_slot + 1 || h.count >= n - 1;
  const order = arr => wrapped ? arr.slice(h.next_slot).concat(arr.slice(0, h.next_slot)) : arr.slice(0, h.next_slot);
  const S = (key, name, short, who, kind, unit) => ({ key, name, short, who, kind, unit, v: order(h[key]) });
  return [
    S("black_population", "Black population", "BPop", "black", "pop", "ants"),
    S("red_population", "Red population", "RPop", "red", "pop", "ants"),
    S("black_food", "Black food", "BFood", "black", "food", "food"),
    S("red_food", "Red food", "RFood", "red", "food", "food"),
    S("black_health", "Black health", "BHealth", "black", "health", "%"),
    S("red_health", "Red health", "RHealth", "red", "health", "%"),
    S("surface_food", "Surface food", "SFood", "food", "pop", "food"),
    S("black_eaten", "Ants eaten", "Eaten", "loss", "pop", "ants"),
    S("black_expired", "Ants expired", "Expired", "loss", "food", "ants"),
    S("black_killed", "Ants killed", "Killed", "loss", "health", "ants"),
  ];
})();
D.histN = D.hist[0].v.length;
D.sampleSteps = 1;
D.scoreNames = ["Colony health", "Foraging", "Eggs hatched", "Fights won", "Colonies started", "Colonies held", "Yard filled", "House filled"];
// advice: the game's current line and whom it concerns
D.advice = (() => {
  const m = ST.message || (ST.messages && ST.messages[0]) || "";
  const i = C.warnings.indexOf(m);
  if (i === 0) return { text: m, who: "me", crit: true };
  if (i === 1) return { text: m, who: "me" };
  if (i === 5) return { text: m, who: "red" };
  return { text: m, who: m ? "colony" : "none" };
})();
D.goal = (() => {
  if (GAME === "quick") return "Goal: kill the red queen";
  if (GAME === "full") return `Black colonies in ${D.yard.black + D.yard.contested} of ${D.yard.yardTiles + D.yard.houseTiles} patches · house ${D.yard.houseHeld} of 25`;
  if (GAME === "tutorial") return `Lesson ${ST.game.tutorial.lesson} of 56`;
  return "No goal, no score";
})();
const lineStyle = s => {
  const col = s.who === "red" ? "var(--red)" : s.who === "food" ? "var(--green)" : s.who === "loss" ? "var(--muted)" : "var(--bone)";
  const dash = s.kind === "pop" ? "" : s.kind === "food" ? "6 4" : "1.5 4";
  return { col, dash, w: s.kind === "pop" ? 2 : 1.75 };
};
const swatch = s => { const st = lineStyle(s); return `<svg viewBox="0 0 18 8"><path d="M0 4h18" fill="none" stroke="${st.col}" stroke-width="2" stroke-dasharray="${st.dash}" stroke-linecap="${st.dash.startsWith("1.5") ? "round" : "butt"}"/></svg>`; };

// Elapsed play in the game's own count: history readings (the game samples itself at a fixed pace).
D.readings = D.histN;
const BLACK_SW = '<i class="sw-b"></i>', RED_SW = '<i class="sw-r"></i>';
// Nest framing: the dug area of each nest (terrain codes below 32 or above 46 are not undug earth)
D.dug = {};
for (const [plane, key] of [["black-nest", "black_nest"], ["red-nest", "red_nest"]]) {
  const T = ST.world.terrain[key]; let x0 = 99, y0 = 99, x1 = -1, y1 = -1, n = 0;
  for (let x = 0; x < 64; x++) for (let y = 1; y < 64; y++) { const c = T[x][y]; if (c !== 46) { n++; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; } }
  const ants = ST.ants[key].filter(a => a), brood = ants.filter(a => a.caste === 0).length;
  D.dug[plane] = n ? { x0, y0: 0, x1, y1, tiles: n, ants: ants.filter(a => a.caste !== 0 && a.caste < 12).length, brood } : null;
}

// The yard is 12 x 16 patches; a patch is named by column letter and row number.
const patchName = (x, y) => "ABCDEFGHIJKL"[x] + (y + 1);
const HOUSE_GOAL = 25;      // the people leave when more than 24 house patches hold a black colony
const cap1 = t => t.charAt(0).toUpperCase() + t.slice(1).toLowerCase();
const TXT = { tri: { behavior: C.bitmapText["4600"].split("\n"), caste: C.bitmapText["4620"].split("\n") }, yard: C.bitmapText["7010"].split("\n"), yardHelp: C.bitmapText["7011"].split("\n"),
  scent: C.bitmapText["5005"].split("\n").map(cap1), off: cap1(C.bitmapText["6000"].split("\n")[0]), views: C.menus[0][3], speeds: C.menus[0][5].slice(2), goto: C.bitmapText["15001"].split("\n").slice(6, 10) };
// The message log. The kit states carry one current message; the list is staged from the game's own lines.
const LOG = (() => {
  if (GAME === "experimental") return [];
  const cur = D.advice.text, W = C.warnings, Pm = C.prompts, e = (text, who, ago, at, extra = {}) => Object.assign({ text, who, ago, at }, extra);
  const l = [];
  if (cur) l.push(e(cur, D.advice.who, "now", 1));
  if (V.scene === "busy") {                             // a dozen in the last minute; two of them still stand as warnings
    l.length = 0;
    l.push(e(W[5], "red", "now", 1, { where: "surface" }), e(W[2], "colony", "4 s", 0.99), e(Pm[11], "me", "9 s", 0.98), e(W[1], "me", "15 s", 0.97), e(W[5], "red", "21 s", 0.96),
      e(C.messages.ant_lion_killed.text, "colony", "26 s", 0.95), e(W[3], "colony", "33 s", 0.94), e(Pm[24], "me", "38 s", 0.93), e(Pm[23], "me", "39 s", 0.93, { detail: C.messages.death_enemy_attack }),
      e(W[2], "colony", "47 s", 0.91), e(W[5], "red", "52 s", 0.9), e(W[1], "me", "58 s", 0.89));
  }
  if (V.scene === "log" || V.bay === "log") l.push(
    e(Pm[11], "me", "10 s", 0.97), e(W[1], "me", "25 s", 0.93), e(W[5], "red", "40 s", 0.86, { where: "surface" }), e(W[2], "colony", "50 s", 0.8),
    e(Pm[24], "me", "1 min", 0.7), e(Pm[23], "me", "1 min", 0.69, { detail: C.messages.death_enemy_attack }), e(C.messages.ant_lion_killed.text, "colony", "2 min", 0.5), e(W[3], "colony", "4 min", 0.12));
  return l;
})();

// The lessons keep their order and goals; where the original text names a control of the 1991
// interface, the wording follows the controls of this one.
const LESSON_WORDS = {
  3: "Try clicking somewhere in the brown dirt near the yellow ant.",
  5: "Now go outside and explore the surface. Click in the blue area at the top to dig a tunnel to the surface.",
  8: "That's right. Now press Home to bring your ant back to the middle of the view.",
  10: "Now it's about time to find some food for your colony. Look at the Map in the corner.",
  12: "Get a bearing on which way the food is located in the patch. Then click on the ground to set off.",
  14: "Very good, you made it. You are probably hungry by now, so point at a piece of food and press E.",
  16: "Now it's time to bring a piece of the food back to your colony. Click on another piece to pick it up.",
  19: "Good, you made it. Now press Space in the tunnel to drop the food.",
  21: "Look for a small rock on the surface that looks like this. Then click on it to pick it up.",
  22: "Good. Now walk somewhere and press Space to drop the rock.",
  24: "Now press 2 to recruit 10 ants.",
  27: "Now, tap the A key and move your ant back and forth over an area.",
  30: "Press X for Exchange, then click on a nearby black ant.",
};
const lessonText = t => LESSON_WORDS[t.step] || sentence(t.text).replace(/double-\s*click/gi, "click");
// What the Tutorial Game has introduced by a given lesson; the interface shows nothing else.
const SHOWN = (() => {
  const all = { nests: true, map: true, orders: true, exchange: true, yard: true, colony: true, messages: true, previews: true, red: true, scent: true };
  if (GAME !== "tutorial") return all;
  const n = ST.game.tutorial.lesson;
  return { nests: n >= 3, map: n >= 10, orders: n >= 24, exchange: n >= 29, yard: n >= 33, colony: n >= 39, messages: n >= 13, previews: n >= 20, red: n >= 51, scent: n >= 27 };
})();
